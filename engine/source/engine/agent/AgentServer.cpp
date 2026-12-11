#include "engine-precompiled-header.h"
#include "AgentServer.h"

#include "engine/Engine.h"
#include "WorldHasher.h"
#include "engine/ecs/GameWorld.h"

#include <iostream>
#include <sstream>
#if !defined(_WIN32)
#include <poll.h>
#include <unistd.h>
#endif

namespace longmarch
{
	namespace
	{
		constexpr const char* kProtocolVersion = "0.1";
		constexpr int kSchemaVersion = 1;

		Json::Value MakeRpcId(const Json::Value& request)
		{
			if (request.isMember("id")) return request["id"];
			return Json::Value(); // notification
		}

		bool HasId(const Json::Value& request)
		{
			return request.isMember("id") && !request["id"].isNull();
		}
	}

	AgentServer* AgentServer::GetInstance()
	{
		static AgentServer instance;
		return &instance;
	}

	AgentServer::~AgentServer()
	{
		Stop();
	}

	void AgentServer::Start()
	{
		if (m_running.exchange(true)) return;
		m_stopRequested.store(false);
		m_reader = std::thread(&AgentServer::ReaderLoop, this);
	}

	void AgentServer::Stop()
	{
		if (!m_running.exchange(false)) return;
		m_stopRequested.store(true);
		if (m_reader.joinable()) m_reader.join();
	}

	void AgentServer::ReaderLoop()
	{
		std::string line;
		while (!m_stopRequested.load())
		{
#if !defined(_WIN32)
			// Poll so Stop() can join even when stdin stays open.
			pollfd fd{ STDIN_FILENO, POLLIN, 0 };
			int ready = ::poll(&fd, 1, 100);
			if (ready <= 0) continue;
#endif
			if (!std::getline(std::cin, line)) break;
			if (line.empty()) continue;

			Json::CharReaderBuilder builder;
			std::string errors;
			std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
			Json::Value request;
			if (!reader->parse(line.data(), line.data() + line.size(), &request, &errors))
			{
				WriteError(Json::Value(), "parse_error", "Invalid JSON: " + errors,
				           "Send one JSON-RPC 2.0 object per line.");
				continue;
			}

			const std::string method = request.get("method", "").asString();
			if (method == "session.handshake" || method == "tools.list")
			{
				HandleImmediate(request);
				continue;
			}

			{
				std::lock_guard<std::mutex> lock(m_queueMutex);
				m_queue.push_back(request);
			}
		}
		m_stopRequested.store(true);
	}

	void AgentServer::HandleImmediate(const Json::Value& request)
	{
		const std::string method = request.get("method", "").asString();
		const Json::Value id = MakeRpcId(request);

		if (method == "session.handshake")
		{
			Json::Value result;
			result["protocol_version"] = kProtocolVersion;
			result["schema_version"] = kSchemaVersion;
			result["engine"] = "Engine2021";
			result["session"] = "local";
			result["capabilities"]["step"] = true;
			result["capabilities"]["pause"] = true;
			result["capabilities"]["hash"] = true;
			result["capabilities"]["capture"] = false;
			WriteResponse(id, result);
			return;
		}

		if (method == "tools.list")
		{
			Json::Value result;
			result["schema_version"] = kSchemaVersion;
			result["tools"] = ToolList();
			WriteResponse(id, result);
			return;
		}
	}

	Json::Value AgentServer::ToolList()
	{
		auto tool = [](const char* name, const char* description, const char* tier,
		               const char* params)
		{
			Json::Value t;
			t["name"] = name;
			t["description"] = description;
			t["tier"] = tier;
			Json::CharReaderBuilder b;
			std::string errs;
			std::unique_ptr<Json::CharReader> r(b.newCharReader());
			Json::Value schema;
			r->parse(params, params + std::strlen(params), &schema, &errs);
			t["input_schema"] = schema;
			return t;
		};

		Json::Value tools(Json::arrayValue);
		tools.append(tool("session.handshake", "Protocol/engine version handshake", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("tools.list", "List available tools and schemas", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("scene.hash", "Deterministic digest of the current world", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("engine.status", "Paused state, frame index, simulation time", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("time.pause", "Pause the simulation loop", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("time.resume", "Resume the simulation loop", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("time.step", "Advance exactly N frames", "mutate",
		                  R"({"type":"object","required":["frames"],"properties":{"frames":{"type":"integer","minimum":1,"maximum":10000},"dt":{"type":"number","minimum":0.0001,"maximum":0.25}}})"));
		tools.append(tool("engine.quit", "Stop the engine process", "destructive",
		                  R"({"type":"object","properties":{}})"));
		return tools;
	}

	void AgentServer::Poll()
	{
		// A step owns the engine until it completes; keep later requests queued.
		if (m_stepActive) return;

		std::deque<Json::Value> requests;
		{
			std::lock_guard<std::mutex> lock(m_queueMutex);
			requests.swap(m_queue);
		}

		for (size_t i = 0; i < requests.size(); ++i)
		{
			HandleOnMainThread(requests[i]);
			if (m_stepActive)
			{
				// Preserve ordering: later requests wait until the step completes.
				std::lock_guard<std::mutex> lock(m_queueMutex);
				m_queue.insert(m_queue.begin(), requests.begin() + i + 1, requests.end());
				break;
			}
		}
	}

	void AgentServer::HandleOnMainThread(const Json::Value& request)
	{
		const std::string method = request.get("method", "").asString();
		const Json::Value id = MakeRpcId(request);

		if (method == "scene.hash")
		{
			const auto hash = WorldHasher::HashCurrentWorld();
			if (!GameWorld::GetCurrent())
			{
				WriteError(id, "engine_not_ready", "No world is loaded yet",
				           "Wait for asset loading to finish, then retry scene.hash.");
				return;
			}
			Json::Value result;
			result["hash"] = WorldHasher::ToHex(hash.hash);
			result["entities"] = Json::Value::Int64(hash.entities);
			result["algorithm"] = hash.algorithm;
			result["frame"] = Json::Value::Int64(m_frame);
			WriteResponse(id, result);
			return;
		}

		if (method == "engine.status")
		{
			Json::Value result;
			result["paused"] = Engine::GetPaused();
			result["frame"] = Json::Value::Int64(m_frame);
			result["sim_time"] = m_simTime;
			WriteResponse(id, result);
			return;
		}

		if (method == "time.pause")
		{
			Engine::SetPaused(true);
			WriteResponse(id, Json::Value(true));
			return;
		}

		if (method == "time.resume")
		{
			Engine::SetFrameTimeOverride(0.0);
			Engine::SetPaused(false);
			WriteResponse(id, Json::Value(true));
			return;
		}

		if (method == "time.step")
		{
			Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const long long frames = params.get("frames", 0).asInt64();
			if (frames <= 0 || frames > 10000)
			{
				WriteError(id, "invalid_params", "frames must be in [1, 10000]",
				           "Send {\"frames\": N} with 1 <= N <= 10000.");
				return;
			}
			if (m_stepActive)
			{
				WriteError(id, "busy", "A time.step is already running",
				           "Wait for the previous step reply before stepping again.");
				return;
			}

			m_stepDt = params.isMember("dt") ? params["dt"].asDouble() : (1.0 / 60.0);
			m_stepRemaining = frames;
			m_stepFrames = frames;
			m_stepActive = true;
			m_stepId = id;
			Engine::SetFrameTimeOverride(m_stepDt);
			Engine::SetPaused(false);
			return; // replied from OnFrameEnd
		}

		if (method == "engine.quit")
		{
			WriteResponse(id, Json::Value(true));
			Engine::SetQuit(true);
			return;
		}

		WriteError(id, "not_implemented", "Method is not implemented yet: " + method,
		           "See tools.list for the current surface (Wave 1 tasks T-001..T-006).");
	}

	void AgentServer::OnFrameEnd()
	{
		++m_frame;
		if (!m_stepActive) return;

		m_simTime += m_stepDt;
		if (--m_stepRemaining <= 0)
		{
			m_stepActive = false;
			Engine::SetPaused(true);

			Json::Value result;
			result["frames"] = Json::Value::Int64(m_stepFrames);
			result["frame"] = Json::Value::Int64(m_frame);
			result["sim_time"] = m_simTime;
			result["dt"] = m_stepDt;
			WriteResponse(m_stepId, result);
			m_stepId = Json::Value();
		}
	}

	void AgentServer::WriteResponse(const Json::Value& id, const Json::Value& result)
	{
		Json::Value response;
		response["jsonrpc"] = "2.0";
		if (!id.isNull()) response["id"] = id;
		response["result"] = result;

		Json::StreamWriterBuilder builder;
		builder["indentation"] = "";
		const std::string text = Json::writeString(builder, response);

		std::lock_guard<std::mutex> lock(m_writeMutex);
		std::cout << text << "\n";
		std::cout.flush();
	}

	void AgentServer::WriteError(const Json::Value& id, const std::string& code,
	                             const std::string& message, const std::string& hint)
	{
		Json::Value response;
		response["jsonrpc"] = "2.0";
		if (!id.isNull()) response["id"] = id;
		response["error"] = MakeError(code, message, hint);

		Json::StreamWriterBuilder builder;
		builder["indentation"] = "";
		const std::string text = Json::writeString(builder, response);

		std::lock_guard<std::mutex> lock(m_writeMutex);
		std::cout << text << "\n";
		std::cout.flush();
	}

	Json::Value AgentServer::MakeError(const std::string& code, const std::string& message,
	                                   const std::string& hint)
	{
		Json::Value error;
		error["code"] = code;
		error["message"] = message;
		error["hint"] = hint;
		return error;
	}
}
