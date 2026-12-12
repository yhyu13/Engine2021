#include "engine-precompiled-header.h"
#include "AgentServer.h"

#include "engine/Engine.h"
#include "engine/window/Window.h"
#include "WorldHasher.h"
#include "engine/ecs/GameWorld.h"
#include "ComponentRegistry.h"
#include "FrameCapture.h"
#include "ErrorCatalog.h"
#include "engine/framerate-controller/FramerateController.h"
#include "engine/core/allocator/MemoryManager.h"
#include "engine/core/utility/RngService.h"
#include "engine/input/InputManager.h"
#include "engine/ui/ImGuiDriver.h"
#include "engine/renderer/Renderer3D.h"
#include "engine/renderer/RendererAPI.h"
#include "engine/ecs/components/PerspectiveCameraCom.h"
#include "engine/ecs/components/IDNameCom.h"
#include "engine/ecs/components/3d/Transform3DCom.h"
#include "engine/ecs/components/ParentCom.h"
#include "engine/ecs/components/ChildrenCom.h"
#include "engine/ecs/components/LightCom.h"
#include "engine/scene-graph/Scene3DManager.h"
#include "engine/ecs/components/3d/Body3DCom.h"
#include "engine/physics/dynamics/RigidBody.h"
#include "engine/ecs/components/3d/Body3DCom.h"
#include "engine/physics/AABB.h"
#include <glad/glad.h>
#include <imgui/imgui.h>

extern "C"
{
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}
#include "engine/scene-graph/Scene3DNode.h"
#include "engine/renderer/material/Material.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <functional>

#include <cmath>
#include <filesystem>
#include <set>
#include <fstream>
#include <iostream>
#include <sstream>
#if !defined(_WIN32)
#include <poll.h>
#include <unistd.h>
#endif

namespace longmarch
{
#if !defined(_WIN32)
	extern "C" void _mcleanup(void);
#endif

	namespace
	{
		int g_luaSteps = 0;
		void LuaLimitHook(lua_State* L, lua_Debug* /*ar*/)
		{
			g_luaSteps -= 1000;
			if (g_luaSteps <= 0)
			{
				luaL_error(L, "instruction limit reached");
			}
		}


		Json::Value BuildHistoryDoc(GameWorld* world, std::size_t& count)
		{
			const auto skipType = [](EntityType t)
			{
				return t == static_cast<EntityType>(EngineEntityType::SCENE_ROOT)
				    || t == static_cast<EntityType>(EngineEntityType::EDITOR_CAMERA)
				    || t == static_cast<EntityType>(EngineEntityType::PLAYER_CAMERA)
				    || t == static_cast<EntityType>(15);
			};
			Json::Value doc;
			doc["schema_version"] = 1;
			doc["hash"] = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			Json::Value entities(Json::arrayValue);
			for (const auto& e : world->CanonicalEntityView())
			{
				if (skipType(e.m_type)) continue;
				Json::Value v;
				v["id"] = Json::Value::UInt(e.m_id);
				v["type"] = Json::Value::UInt(e.m_type);
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) v["name"] = n->GetName();
				bool is3d = false;
				if (auto scene = world->GetComponent<Scene3DCom>(e); scene.Valid())
				{
					is3d = true;
					auto data = scene->GetSceneData(false);
					if (data && !data->Name().empty() && data->Name() != "None") v["prefab"] = data->Name();
				}
				v["kind"] = is3d ? "3d" : "empty";
				if (auto tr = world->GetComponent<Transform3DCom>(e); tr.Valid())
				{
					const auto pos = tr->GetGlobalPos();
					const auto scale = tr->GetGlobalScale();
					Json::Value pj(Json::arrayValue); pj.append(pos.x); pj.append(pos.y); pj.append(pos.z);
					Json::Value sj(Json::arrayValue); sj.append(scale.x); sj.append(scale.y); sj.append(scale.z);
					v["position"] = pj;
					v["scale"] = sj;
				}
				entities.append(v);
			}
			doc["entities"] = entities;
			count = entities.size();
			return doc;
		}

		std::size_t RestoreHistoryDoc(GameWorld* world, const Json::Value& doc)
		{
			std::set<std::uint32_t> keep;
			std::size_t restored = 0;
			for (const auto& entry : doc["entities"])
			{
				const std::uint32_t savedId = entry.get("id", 0).asUInt();
				Entity target = world->GetEntityFromID(savedId);
				if (!target.Valid() || !world->HasEntity(target))
				{
					target = Entity();
					const std::string name = entry.get("name", "").asString();
					if (!name.empty())
					{
						for (const auto& e : world->CanonicalEntityView())
						{
							if (auto n = world->GetComponent<IDNameCom>(e); n.Valid() && n->GetName() == name)
							{ target = e; break; }
						}
					}
				}
				if (!target.Valid() || !world->HasEntity(target))
				{
					const std::string kind = entry.get("kind", "empty").asString();
					const EntityType type = static_cast<EntityType>(entry.get("type", 0).asUInt());
					auto decorator = (kind == "3d")
						? world->GenerateEntity3DNoCollision(type, true, true)
						: world->GenerateEntity(type, true, true);
					target = decorator.GetEntity();
					const std::string prefab = entry.get("prefab", "").asString();
					if (!prefab.empty() && ResourceManager<Scene3DNode>::GetInstance()->Has(prefab))
						Scene3DManager::GetInstance()->LoadSceneNodeToEntity(decorator, prefab);
				}
				if (entry.isMember("name"))
				{
					if (auto n = world->GetComponent<IDNameCom>(target); n.Valid()) n->SetName(entry["name"].asString());
				}
				if (auto tr = world->GetComponent<Transform3DCom>(target); tr.Valid())
				{
					if (entry["position"].isArray())
						tr->SetGlobalPos(Vec3f(entry["position"][0].asFloat(), entry["position"][1].asFloat(), entry["position"][2].asFloat()));
					if (entry["scale"].isArray())
						tr->SetGlobalScale(Vec3f(entry["scale"][0].asFloat(), entry["scale"][1].asFloat(), entry["scale"][2].asFloat()));
				}
				keep.insert(target.m_id);
				++restored;
			}
			// Delete savable entities that did not exist in the snapshot.
			const auto skipType = [](EntityType t)
			{
				return t == static_cast<EntityType>(EngineEntityType::SCENE_ROOT)
				    || t == static_cast<EntityType>(EngineEntityType::EDITOR_CAMERA)
				    || t == static_cast<EntityType>(EngineEntityType::PLAYER_CAMERA)
				    || t == static_cast<EntityType>(15);
			};
			auto existing = world->CanonicalEntityView();
			for (auto it = existing.rbegin(); it != existing.rend(); ++it)
			{
				if (skipType(it->m_type) || !world->HasEntity(*it) || keep.count(it->m_id)) continue;
				if (auto par = world->GetComponent<ParentCom>(*it); par.Valid())
				{
					const Entity parent = par->GetParent();
					if (parent.Valid() && world->HasEntity(parent))
						if (auto pc = world->GetComponent<ChildrenCom>(parent); pc.Valid()) pc->RemoveEntity(*it);
				}
				world->RemoveEntity(*it);
			}
			for (const auto& e : world->CanonicalEntityView())
			{
				auto children = world->GetComponent<ChildrenCom>(e);
				if (!children.Valid()) continue;
				const auto kids = children->GetChildren();
				for (const auto& child : kids)
					if (!world->HasEntity(child)) children->RemoveEntity(child);
			}
			return restored;
		}

		bool ValidateRelativePath(const std::string& path, std::string& error)
		{
			if (path.empty()) { error = "path is empty"; return false; }
			const fs::path p(path);
			if (p.is_absolute()) { error = "path must be relative"; return false; }
			for (const auto& part : p) if (part == "..") { error = "path may not contain '..'"; return false; }
			return true;
		}

		std::string FnvHashFile(const fs::path& path)
		{
			std::ifstream in(path, std::ios::binary);
			if (!in) return "";
			std::uint64_t h = 1469598103934665603ull;
			char buf[64 * 1024];
			while (in.read(buf, sizeof(buf)) || in.gcount() > 0)
			{
				for (std::streamsize i = 0; i < in.gcount(); ++i)
				{
					h ^= static_cast<unsigned char>(buf[i]);
					h *= 1099511628211ull;
				}
			}
			char out[32];
			std::snprintf(out, sizeof(out), "0x%016llx", static_cast<unsigned long long>(h));
			return out;
		}


		bool SpawnOp(GameWorld* world, const Json::Value& params, Json::Value& out,
		             std::string& error, std::string& hint)
		{
			if (!world) { error = "no world"; hint = "Wait for asset loading to finish."; return false; }
			const std::string kind = params.get("kind", "empty").asString();
			const EntityType type = static_cast<EntityType>(params.get("type", 0).asUInt());
			// Engine singleton types are looked up with GetTheOnlyEntityWithType;
			// a second instance aborts systems mid-frame.
			if (type == static_cast<EntityType>(EngineEntityType::SCENE_ROOT)
			    || type == static_cast<EntityType>(EngineEntityType::EDITOR_CAMERA)
			    || type == static_cast<EntityType>(EngineEntityType::PLAYER_CAMERA))
			{
				error = "type " + std::to_string(static_cast<std::uint32_t>(type)) + " is a singleton";
				hint = "Spawn STATIC_OBJ (2) or an app-defined non-singleton type.";
				return false;
			}
			const bool addToRoot = params.get("add_to_root", true).asBool();
			const std::string name = params.get("name", "").asString();
			auto decorator = (kind == "3d")
				? world->GenerateEntity3DNoCollision(type, true, addToRoot)
				: ((kind == "physics")
					? world->GenerateEntity3D(type, true, addToRoot)
					: world->GenerateEntity(type, true, addToRoot));
			const Entity e = decorator.GetEntity();
			if (kind == "physics")
			{
				const std::string prefab = params.get("prefab", "sphere").asString();
				auto resources = ResourceManager<Scene3DNode>::GetInstance();
				if (resources->Has(prefab))
				{
					Scene3DManager::GetInstance()->LoadSceneNodeToEntity(decorator, prefab);
				}
				if (auto body = world->GetComponent<Body3DCom>(e); body.Valid())
				{
					body->m_rigidBodyInfo.type = RBType::dynamicBody;
					body->m_rigidBodyInfo.mass = params.get("mass", 1.0f).asFloat();
					body->m_rigidBodyInfo.linearDamping = params.get("linear_damping", 0.0f).asFloat();
				}
			}
			if (!name.empty())
			{
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) n->SetName(name);
			}
			out["entity"] = Json::Value::UInt(e.m_id);
			out["kind"] = kind;
			out["name"] = name;
			if ((kind == "3d" || kind == "physics") && params["position"].isArray())
			{
				const auto pos = Vec3f(params["position"][0].asFloat(), params["position"][1].asFloat(),
				                       params["position"][2].asFloat());
				if (auto t = world->GetComponent<Transform3DCom>(e); t.Valid())
				{
					t->SetGlobalPos(pos);
					if (kind == "physics" && params["velocity"].isArray())
					{
						const Vec3f vel(params["velocity"][0].asFloat(), params["velocity"][1].asFloat(),
						                params["velocity"][2].asFloat());
						t->SetGlobalVel(vel);
						Json::Value vj(Json::arrayValue); vj.append(vel.x); vj.append(vel.y); vj.append(vel.z);
						out["velocity"] = vj;
					}
				}
				Json::Value pj(Json::arrayValue); pj.append(pos.x); pj.append(pos.y); pj.append(pos.z);
				out["position"] = pj;
			}
			return true;
		}

		bool DeleteOp(GameWorld* world, const Json::Value& params, Json::Value& out,
		              std::string& code, std::string& error, std::string& hint)
		{
			if (!world) { code = "engine_not_ready"; error = "no world"; hint = "Wait for loading."; return false; }
			const Entity e = world->GetEntityFromID(params.get("entity", 0).asUInt());
			if (!e.Valid() || !world->HasEntity(e))
			{
				code = "unknown_entity";
				error = "entity not found";
				hint = "Use scene.snapshot to list entity ids.";
				return false;
			}
			const bool subtree = params.get("mode", "single").asString() == "subtree";
			if (auto children = world->GetComponent<ChildrenCom>(e);
			    children.Valid() && !children->GetChildren().empty() && !subtree)
			{
				code = "invalid_params";
				error = "entity has children";
				hint = "Pass {\"mode\":\"subtree\"} to delete the entity and its descendants.";
				return false;
			}
			std::size_t deleted = 0;
			std::function<void(Entity)> erase = [&](Entity victim)
			{
				if (!world->HasEntity(victim)) return;
				if (auto ch = world->GetComponent<ChildrenCom>(victim); ch.Valid())
				{
					const auto kids = ch->GetChildren();
					for (const auto& kid : kids) erase(kid);
				}
				if (auto par = world->GetComponent<ParentCom>(victim); par.Valid())
				{
					const Entity parent = par->GetParent();
					if (parent.Valid() && world->HasEntity(parent))
					{
						if (auto pc = world->GetComponent<ChildrenCom>(parent); pc.Valid())
						{
							pc->RemoveEntity(victim);
						}
					}
				}
				world->RemoveEntity(victim);
				++deleted;
			};
			erase(e);
			out["deleted"] = Json::Value::UInt(e.m_id);
			out["deleted_count"] = Json::Value::UInt64(deleted);
			return true;
		}

		Json::Value CurrentFieldValue(GameWorld* world, const ComponentRegistry::PatchOp& op)
		{
			const Entity e = world->GetEntityFromID(op.entityId);
			if (op.component == "Transform3DCom")
			{
				auto transform = world->GetComponent<Transform3DCom>(e);
				if (transform.Valid())
				{
					const Vec3f v = op.field == "position" ? transform->GetGlobalPos() : transform->GetGlobalScale();
					Json::Value a(Json::arrayValue);
					a.append(v.x); a.append(v.y); a.append(v.z);
					return a;
				}
			}
			else if (op.component == "IDNameCom" && op.field == "name")
			{
				auto name = world->GetComponent<IDNameCom>(e);
				if (name.Valid()) return name->GetName();
			}
			return Json::Value();
		}

		Json::Value ProposalChanges(GameWorld* world, const LongMarch_Vector<ComponentRegistry::PatchOp>& ops)
		{
			Json::Value changes(Json::arrayValue);
			for (const auto& op : ops)
			{
				Json::Value c;
				c["entity"] = Json::Value::UInt(op.entityId);
				c["component"] = op.component;
				c["field"] = op.field;
				c["from"] = CurrentFieldValue(world, op);
				c["to"] = op.value;
				changes.append(c);
			}
			return changes;
		}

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

	void AgentServer::Start(int exitAfter)
	{
		m_exitAfter = exitAfter;
		m_completed = 0;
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
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			if (params.isMember("protocol_version"))
			{
				const std::string requested = params["protocol_version"].asString();
				const std::string majorWanted = std::string(kProtocolVersion).substr(0, 1);
				const std::string majorGot = requested.substr(0, 1);
				if (majorGot != majorWanted)
				{
					WriteError(id, "protocol_incompatible",
					           "client protocol " + requested + " is incompatible",
					           "This build implements protocol " + std::string(kProtocolVersion) + ".");
					return;
				}
			}
			Json::Value result;
			result["protocol_version"] = kProtocolVersion;
			result["schema_version"] = kSchemaVersion;
			result["engine"] = "Engine2021";
			result["session"] = m_sessionId;
			result["capabilities"]["step"] = true;
			result["capabilities"]["pause"] = true;
			result["capabilities"]["hash"] = true;
			result["capabilities"]["snapshot"] = true;
			result["capabilities"]["patch"] = true;
			result["capabilities"]["deterministic_scheduling"] = Engine::GetDeterministicScheduling();
			result["granted_tiers"].append("read");
			result["granted_tiers"].append("mutate");
			if (m_grantedDestructive) result["granted_tiers"].append("destructive");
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
		tools.append(tool("schema.components", "Component types, fields and defaults", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("scene.snapshot", "World snapshot sorted by entity id", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("events.subscribe", "Filter events returned by poll when types are omitted", "mutate",
		                  R"({"type":"object","properties":{"types":{"type":"array","items":{"type":"string"}}}})"));
		tools.append(tool("events.poll", "Read events after a cursor", "read",
		                  R"({"type":"object","properties":{"since":{"type":"integer","minimum":0},"types":{"type":"array","items":{"type":"string"}},"limit":{"type":"integer","maximum":500}}})"));
		tools.append(tool("events.emit", "Emit a custom agent event", "mutate",
		                  R"({"type":"object","required":["type"],"properties":{"type":{"type":"string"},"data":{}}})"));
		tools.append(tool("session.use", "Select the logical session id used for leases/proposals", "mutate",
		                  R"({"type":"object","required":["id"],"properties":{"id":{"type":"string"}}})"));
		tools.append(tool("history.capture", "Capture an in-memory world snapshot", "mutate",
		                  R"({"type":"object","required":["name"],"properties":{"name":{"type":"string"}}})"));
		tools.append(tool("history.restore", "Restore an in-memory snapshot by patching existing entities", "mutate",
		                  R"({"type":"object","required":["name"],"properties":{"name":{"type":"string"}}})"));
		tools.append(tool("history.list", "List in-memory snapshots", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("hook.set", "Install a frame-end Lua hook that can veto one mutation", "mutate",
		                  R"({"type":"object","required":["code"],"properties":{"code":{"type":"string"}}})"));
		tools.append(tool("hook.clear", "Remove the frame-end hook", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("memory.track", "Enable/disable allocation site tracking", "mutate",
		                  R"({"type":"object","required":["enabled"],"properties":{"enabled":{"type":"boolean"}}})"));
		tools.append(tool("memory.sites", "Report tracked allocation sites", "read",
		                  R"({"type":"object","properties":{"limit":{"type":"integer","minimum":1,"maximum":200}}})"));
		tools.append(tool("memory.check", "Step frames and report managed-memory growth", "mutate",
		                  R"({"type":"object","required":["frames"],"properties":{"frames":{"type":"integer","minimum":1,"maximum":10000}}})"));
		tools.append(tool("lua.eval", "Run Lua in a sandboxed state with an instruction limit", "mutate",
		                  R"({"type":"object","required":["code"],"properties":{"code":{"type":"string"},"limit":{"type":"integer","minimum":100,"maximum":10000000}}})"));
		tools.append(tool("light.profile", "Apply a named lighting preset", "mutate",
		                  R"({"type":"object","required":["name"],"properties":{"name":{"type":"string","enum":["day","dusk","night"]}}})"));
		tools.append(tool("light.intensity", "Set a light's intensity multiplier", "mutate",
		                  R"({"type":"object","required":["entity","value"],"properties":{"entity":{"type":"integer"},"value":{"type":"number","minimum":0,"maximum":100}}})"));
		tools.append(tool("render.validate", "Check render feature combinations", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("shader.compile", "Compile GLSL and return structured diagnostics", "mutate",
		                  R"({"type":"object","required":["stage","source"],"properties":{"stage":{"type":"string","enum":["vertex","fragment","compute"]},"source":{"type":"string"}}})"));
		tools.append(tool("material.get", "Read material parameters of an entity", "read",
		                  R"({"type":"object","required":["entity"],"properties":{"entity":{"type":"integer"}}})"));
		tools.append(tool("material.graph", "Apply a JSON material parameter graph", "mutate",
		                  R"({"type":"object","required":["entity","graph"],"properties":{"entity":{"type":"integer"},"graph":{"type":"object"}}})"));
		tools.append(tool("material.color", "Set the diffuse color of an entity's materials", "mutate",
		                  R"({"type":"object","required":["entity","color"],"properties":{"entity":{"type":"integer"},"color":{"type":"array","items":{"type":"number","minimum":0,"maximum":1}}}})"));
		tools.append(tool("render.state", "Renderer feature flags", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("render.set", "Toggle a renderer feature", "mutate",
		                  R"({"type":"object","required":["feature","enabled"],"properties":{"feature":{"type":"string"},"enabled":{"type":"boolean"}}})"));
		tools.append(tool("input.key", "Inject a keyboard action (tap/press/release)", "mutate",
		                  R"({"type":"object","required":["key"],"properties":{"key":{"type":"integer","minimum":0,"maximum":512},"action":{"type":"string","enum":["tap","press","release"]}}})"));
		tools.append(tool("input.state", "Read injected key state", "read",
		                  R"({"type":"object","required":["key"],"properties":{"key":{"type":"integer"}}})"));
		tools.append(tool("input.mouse", "Inject a cursor position", "mutate",
		                  R"({"type":"object","required":["x","y"],"properties":{"x":{"type":"number"},"y":{"type":"number"}}})"));
		tools.append(tool("entity.instantiate", "Instantiate a loaded scene-node prefab", "mutate",
		                  R"({"type":"object","required":["name"],"properties":{"name":{"type":"string"},"position":{"type":"array","items":{"type":"number"}},"type":{"type":"integer"},"add_to_root":{"type":"boolean"}}})"));
		tools.append(tool("entity.spawn", "Create an entity, optionally 3D with a transform", "mutate",
		                  R"({"type":"object","properties":{"name":{"type":"string"},"kind":{"type":"string","enum":["empty","3d"]},"type":{"type":"integer"},"position":{"type":"array","items":{"type":"number"}},"add_to_root":{"type":"boolean"}}})"));
		tools.append(tool("overlay.text", "Draw screen-space text for N frames", "mutate",
		                  R"({"type":"object","required":["text"],"properties":{"text":{"type":"string"},"x":{"type":"number"},"y":{"type":"number"},"scale":{"type":"number"},"color":{"type":"array"},"frames":{"type":"integer","maximum":600}}})"));
		tools.append(tool("overlay.entity", "Draw text anchored to an entity's world position", "mutate",
		                  R"({"type":"object","required":["entity","text"],"properties":{"entity":{"type":"integer"},"text":{"type":"string"},"offset":{"type":"array"},"scale":{"type":"number"},"color":{"type":"array"},"frames":{"type":"integer","maximum":600}}})"));
		tools.append(tool("overlay.clear", "Clear overlay text", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("debug.lines", "Draw screen-space lines for N frames", "mutate",
		                  R"({"type":"object","required":["lines"],"properties":{"frames":{"type":"integer","minimum":1,"maximum":600},"lines":{"type":"array"}}})"));
		tools.append(tool("debug.clear", "Clear pending debug lines", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("scene.bounds", "Report transform/AABB bounds and validity", "read",
		                  R"({"type":"object","required":["entity"],"properties":{"entity":{"type":"integer"}}})"));
		tools.append(tool("scene.check_refs", "Validate parent/child references", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("debug.orphan", "Remove an entity without detaching its parent (validation)", "destructive",
		                  R"({"type":"object","required":["entity"],"properties":{"entity":{"type":"integer"}}})"));
		tools.append(tool("scene.count", "Count entities by component via the archetype index", "read",
		                  R"({"type":"object","required":["component"],"properties":{"component":{"type":"string"}}})"));
		tools.append(tool("scene.find", "List entities by component via the archetype index", "read",
		                  R"({"type":"object","required":["component"],"properties":{"component":{"type":"string"},"limit":{"type":"integer","maximum":500}}})"));
		tools.append(tool("scene.query", "Sphere or ray query over entity AABBs", "read",
		                  R"({"type":"object","properties":{"center":{"type":"array"},"radius":{"type":"number"},"origin":{"type":"array"},"direction":{"type":"array"},"max_distance":{"type":"number"},"limit":{"type":"integer","maximum":200}}})"));
		tools.append(tool("entity.find_name", "Find an entity by its IDNameCom name", "read",
		                  R"({"type":"object","required":["name"],"properties":{"name":{"type":"string"}}})"));
		tools.append(tool("entity.unpack", "Detach an instantiated entity from its prefab (already independent)", "mutate",
		                  R"({"type":"object","required":["entity"],"properties":{"entity":{"type":"integer"}}})"));
		tools.append(tool("entity.reparent", "Reparent an entity, preserving world transform", "mutate",
		                  R"({"type":"object","required":["entity","parent"],"properties":{"entity":{"type":"integer"},"parent":{"type":"integer"}}})"));
		tools.append(tool("entity.info", "Entity name, parent, children and position", "read",
		                  R"({"type":"object","required":["entity"],"properties":{"entity":{"type":"integer"}}})"));
		tools.append(tool("entity.batch", "Spawn/delete several entities with per-item results", "mutate",
		                  R"({"type":"object","required":["ops"],"properties":{"ops":{"type":"array","items":{"type":"object","required":["op"],"properties":{"op":{"type":"string","enum":["spawn","delete"]}}}}}})"));
		tools.append(tool("scene.delete", "Delete an entity (destructive)", "destructive",
		                  R"({"type":"object","required":["entity"],"properties":{"entity":{"type":"integer"}}})"));
		tools.append(tool("session.grant", "Grant a tool tier to this session", "mutate",
		                  R"({"type":"object","required":["tier"],"properties":{"tier":{"type":"string"}}})"));
		tools.append(tool("scene.patch", "Atomically patch component fields", "mutate",
		                  R"({"type":"object","required":["ops"],"properties":{"ops":{"type":"array","items":{"type":"object","required":["entity","component","field","value"],"properties":{"entity":{"type":"integer"},"component":{"type":"string"},"field":{"type":"string"},"value":{}}}}}})"));
		tools.append(tool("engine.capabilities", "Build, backends, features and known gaps", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("scene.validate", "Check transform/name invariants in the world", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("scene.save", "Save blessed scene state to a JSON file", "mutate",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("scene.load", "Replace saved entities from a scene file (destructive)", "destructive",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("asset.validate", "Check that 3D entities have loaded scene nodes", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("selection.set", "Store a named entity selection", "mutate",
		                  R"({"type":"object","required":["name","entities"],"properties":{"name":{"type":"string"},"entities":{"type":"array","items":{"type":"integer"}}}})"));
		tools.append(tool("selection.add", "Add entities to a named selection", "mutate",
		                  R"({"type":"object","required":["name","entities"],"properties":{"name":{"type":"string"},"entities":{"type":"array","items":{"type":"integer"}}}})"));
		tools.append(tool("selection.clear", "Remove a named selection", "mutate",
		                  R"({"type":"object","required":["name"],"properties":{"name":{"type":"string"}}})"));
		tools.append(tool("selection.list", "List named selections", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("proposal.stage", "Stage a scene patch for review", "mutate",
		                  R"({"type":"object","required":["ops"],"properties":{"name":{"type":"string"},"owner":{"type":"string"},"ops":{"type":"array"}}})"));
		tools.append(tool("proposal.list", "List staged proposals", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("proposal.show", "Show a proposal diff", "read",
		                  R"({"type":"object","required":["proposal"],"properties":{"proposal":{"type":"integer"}}})"));
		tools.append(tool("proposal.apply", "Apply a staged proposal atomically", "mutate",
		                  R"({"type":"object","required":["proposal"],"properties":{"proposal":{"type":"integer"}}})"));
		tools.append(tool("proposal.drop", "Drop a staged proposal", "mutate",
		                  R"({"type":"object","required":["proposal"],"properties":{"proposal":{"type":"integer"}}})"));
		tools.append(tool("lease.acquire", "Lease entities to an owner", "mutate",
		                  R"({"type":"object","required":["entities"],"properties":{"entities":{"type":"array","items":{"type":"integer"}},"owner":{"type":"string"}}})"));
		tools.append(tool("lease.release", "Release entity leases for an owner", "mutate",
		                  R"({"type":"object","required":["entities"],"properties":{"entities":{"type":"array","items":{"type":"integer"}},"owner":{"type":"string"}}})"));
		tools.append(tool("lease.list", "List current entity leases", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("config.get", "Read live runtime configuration", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("config.set", "Change a runtime setting without restart", "mutate",
		                  R"({"type":"object","required":["key","value"],"properties":{"key":{"type":"string"},"value":{}}})"));
		tools.append(tool("limits.set", "Set runtime entity limit (0 disables)", "mutate",
		                  R"({"type":"object","required":["max_entities"],"properties":{"max_entities":{"type":"integer","minimum":0}}})"));
		tools.append(tool("limits.get", "Read runtime limits", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("watchdog.configure", "Detect frames slower than a threshold", "mutate",
		                  R"({"type":"object","properties":{"enabled":{"type":"boolean"},"max_frame_ms":{"type":"number"}}})"));
		tools.append(tool("jobs.submit", "Run an asset hash/list job asynchronously", "mutate",
		                  R"({"type":"object","required":["tool","params"],"properties":{"tool":{"type":"string","enum":["asset.hash","asset.list"]},"params":{"type":"object"}}})"));
		tools.append(tool("jobs.status", "Status/result of an async job", "read",
		                  R"({"type":"object","required":["job"],"properties":{"job":{"type":"integer"}}})"));
		tools.append(tool("jobs.wait", "Wait up to timeout_ms for a job", "read",
		                  R"({"type":"object","required":["job"],"properties":{"job":{"type":"integer"},"timeout_ms":{"type":"integer"}}})"));
		tools.append(tool("jobs.cancel", "Request cancellation of a job", "mutate",
		                  R"({"type":"object","required":["job"],"properties":{"job":{"type":"integer"}}})"));
		tools.append(tool("asset.stat", "Stat and hash one asset file", "read",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("asset.list", "List files under an asset directory", "read",
		                  R"({"type":"object","required":["dir"],"properties":{"dir":{"type":"string"},"recursive":{"type":"boolean"},"limit":{"type":"integer","minimum":1,"maximum":500}}})"));
		tools.append(tool("errors.list", "Stable error codes with hints and docs", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("engine.status", "Paused state, frame index, simulation time", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("log.query", "Tail engine log lines from a byte cursor", "read",
		                  R"({"type":"object","properties":{"since":{"type":"integer","minimum":0},"limit":{"type":"integer","minimum":1,"maximum":500},"contains":{"type":"string"}}})"));
		tools.append(tool("frame.seed", "Reseed the fx stream every frame from a base seed", "mutate",
		                  R"({"type":"object","required":["seed"],"properties":{"seed":{"type":"integer"}}})"));
		tools.append(tool("rng.seed", "Reseed a named RNG stream", "mutate",
		                  R"({"type":"object","required":["seed"],"properties":{"stream":{"type":"string"},"seed":{"type":"integer"}}})"));
		tools.append(tool("rng.draw", "Draw values from a named RNG stream", "mutate",
		                  R"({"type":"object","required":[],"properties":{"stream":{"type":"string"},"count":{"type":"integer","minimum":1,"maximum":1024}}})"));
		tools.append(tool("camera.set", "Move a perspective camera", "mutate",
		                  R"({"type":"object","required":["position","target"],"properties":{"entity":{"type":"integer"},"name":{"type":"string"},"position":{"type":"array","items":{"type":"number"}},"target":{"type":"array","items":{"type":"number"}}}})"));
		tools.append(tool("engine.systems", "Component systems in the current world", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("metrics.snapshot", "FPS, frame time, entities, managed memory", "read",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("time.pause", "Pause the simulation loop", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("time.resume", "Resume the simulation loop", "mutate",
		                  R"({"type":"object","properties":{}})"));
		tools.append(tool("time.step", "Advance exactly N frames", "mutate",
		                  R"({"type":"object","required":["frames"],"properties":{"frames":{"type":"integer","minimum":1,"maximum":10000},"dt":{"type":"number","minimum":0.0001,"maximum":0.25}}})"));
		tools.append(tool("frame.capture", "Capture the presented frame to PNG", "mutate",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("asset.inspect", "Headlessly load a mesh file and report its contents", "read",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("asset.thumbnail", "Capture a preview PNG and manifest for an entity", "mutate",
		                  R"({"type":"object","required":["entity","path"],"properties":{"entity":{"type":"integer"},"path":{"type":"string"}}})"));
		tools.append(tool("capture.gpu", "Request a RenderDoc GPU capture when available", "mutate",
		                  R"({"type":"object","properties":{"path":{"type":"string"}}})"));
		tools.append(tool("frame.read", "Read back-buffer region color statistics", "mutate",
		                  R"({"type":"object","required":["x","y","width","height"],"properties":{"x":{"type":"integer","minimum":0},"y":{"type":"integer","minimum":0},"width":{"type":"integer","minimum":1},"height":{"type":"integer","minimum":1}}})"));
		tools.append(tool("frame.compare", "Pixel-diff two PNG captures", "read",
		                  R"({"type":"object","required":["a","b"],"properties":{"a":{"type":"string"},"b":{"type":"string"},"tolerance":{"type":"integer","minimum":0,"maximum":255}}})"));
		tools.append(tool("journal.export", "Write the command journal to a JSON file", "mutate",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("journal.replay", "Re-apply scene.patch entries from an exported journal", "mutate",
		                  R"({"type":"object","required":["path"],"properties":{"path":{"type":"string"}}})"));
		tools.append(tool("journal.query", "Read the command journal since a cursor", "read",
		                  R"({"type":"object","properties":{"since":{"type":"integer","minimum":0},"limit":{"type":"integer","minimum":1,"maximum":500}}})"));
		tools.append(tool("engine.quit", "Stop the engine process", "destructive",
		                  R"({"type":"object","properties":{}})"));
		return tools;
	}

	void AgentServer::Poll()
	{
		if (m_gpuQueryEnded)
		{
			GLuint available = 0;
			glGetQueryObjectuiv(m_gpuQuery, GL_QUERY_RESULT_AVAILABLE, &available);
			if (available)
			{
				GLuint64 ns = 0;
				glGetQueryObjectui64v(m_gpuQuery, GL_QUERY_RESULT, &ns);
				m_lastGpuMs = static_cast<double>(ns) / 1e6;
				m_gpuTimerReady = true;
				m_gpuQueryEnded = false;
			}
		}
		if (!m_gpuQueryActive && !m_gpuQueryEnded)
		{
			if (m_gpuQuery == 0) glGenQueries(1, &m_gpuQuery);
			glBeginQuery(GL_TIME_ELAPSED, m_gpuQuery);
			m_gpuQueryActive = true;
		}

		// A step or capture owns the engine until it completes; keep later
		// requests queued so ordering is preserved.
		if (m_stepActive || m_capturePending || m_readPending) return;

		std::deque<Json::Value> requests;
		{
			std::lock_guard<std::mutex> lock(m_queueMutex);
			requests.swap(m_queue);
		}

		for (size_t i = 0; i < requests.size(); ++i)
		{
			HandleOnMainThread(requests[i]);
			if (m_stepActive || m_capturePending || m_readPending)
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

		static const std::set<std::string> kMutating = {
			"scene.patch", "scene.delete", "scene.load", "entity.spawn",
			"entity.instantiate", "entity.batch", "entity.reparent",
			"material.color", "light.profile", "light.intensity"
		};
		if (m_vetoOnce && kMutating.count(method))
		{
			m_vetoOnce = false;
			WriteError(id, "vetoed", "frame-end hook vetoed the next mutation",
			           "Call hook.clear or let the hook return true.");
			return;
		}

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
			AfterCompleted();
			return;
		}

		if (method == "schema.components")
		{
			WriteResponse(id, ComponentRegistry::Schema());
			AfterCompleted();
			return;
		}

		if (method == "scene.snapshot")
		{
			GameWorld* world = GameWorld::GetCurrent();
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world is loaded yet",
				           "Wait for asset loading to finish, then retry scene.snapshot.");
				return;
			}
			Json::Value entities(Json::arrayValue);
			for (const auto& e : world->CanonicalEntityView())
			{
				entities.append(ComponentRegistry::SnapshotEntity(world, e));
			}
			const auto hash = WorldHasher::HashCurrentWorld();
			Json::Value result;
			result["schema_version"] = 1;
			result["world"] = world->GetName();
			result["hash"] = WorldHasher::ToHex(hash.hash);
			result["entities"] = entities;
			WriteResponse(id, result);
			return;
		}

		if (method == "session.grant")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string tier = params.get("tier", "").asString();
			if (tier == "destructive")
			{
				m_grantedDestructive = true;
			}
			else if (tier != "read" && tier != "mutate")
			{
				WriteError(id, "invalid_params", "unknown tier '" + tier + "'",
				           "Allowed tiers: read, mutate, destructive.");
				return;
			}
			Json::Value result;
			result["granted_tiers"].append("read");
			result["granted_tiers"].append("mutate");
			if (m_grantedDestructive) result["granted_tiers"].append("destructive");
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "events.subscribe")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			m_eventTypes.clear();
			if (params["types"].isArray())
			{
				for (const auto& v : params["types"]) m_eventTypes.insert(v.asString());
			}
			Json::Value result;
			result["types"] = Json::Value(Json::arrayValue);
			for (const auto& type : m_eventTypes) result["types"].append(type);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "events.emit")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string type = params.get("type", "").asString();
			if (type.empty())
			{
				WriteError(id, "invalid_params", "type is required",
				           "Send {\"type\":\"custom\",\"data\":{}}.");
				return;
			}
			AgentEvent event;
			event.seq = m_nextEvent++;
			event.type = type;
			event.time = std::chrono::duration<double>(
				std::chrono::system_clock::now().time_since_epoch()).count();
			event.data = params.get("data", Json::Value(Json::objectValue));
			m_events.push_back(event);
			while (m_events.size() > 1000) m_events.pop_front();
			Json::Value result;
			result["seq"] = Json::Value::UInt64(event.seq);
			result["type"] = type;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "events.poll")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::uint64_t since = params.get("since", 0).asUInt64();
			const std::uint64_t limit = std::min<std::uint64_t>(params.get("limit", 100).asUInt64(), 500);
			std::set<std::string> filter;
			if (params["types"].isArray()) for (const auto& v : params["types"]) filter.insert(v.asString());
			else filter = m_eventTypes;
			Json::Value events(Json::arrayValue);
			std::uint64_t cursor = since;
			for (const auto& e : m_events)
			{
				if (e.seq <= since) continue;
				if (!filter.empty() && !filter.count(e.type)) continue;
				if (events.size() >= limit) break;
				Json::Value v;
				v["seq"] = Json::Value::UInt64(e.seq);
				v["type"] = e.type;
				v["time"] = e.time;
				v["data"] = e.data;
				events.append(v);
				cursor = e.seq;
			}
			Json::Value result;
			result["events"] = events;
			result["next_cursor"] = Json::Value::UInt64(cursor);
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "session.use")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string newSession = params.get("id", "").asString();
			if (newSession.empty())
			{
				WriteError(id, "invalid_params", "id is required", "Send {\"id\":\"A\"}.");
				return;
			}
			if (params.get("isolate_world", false).asBool() && world)
			{
				std::size_t ignored = 0;
				const Json::Value current = BuildHistoryDoc(world, ignored);
				if (!m_hasIsolationBaseline)
				{
					m_isolationBaseline = current;
					m_hasIsolationBaseline = true;
				}
				m_sessionWorlds[m_sessionId] = current;
				auto it = m_sessionWorlds.find(newSession);
				if (it == m_sessionWorlds.end())
				{
					m_sessionWorlds[newSession] = m_isolationBaseline;
					it = m_sessionWorlds.find(newSession);
				}
				RestoreHistoryDoc(world, it->second);
			}
			m_sessionId = newSession;
			Json::Value result;
			result["session"] = m_sessionId;
			result["isolated_world"] = params.get("isolate_world", false).asBool();
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "history.capture")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("name", "").asString();
			if (!world || name.empty())
			{
				WriteError(id, "invalid_params", "name and a loaded world are required", "Send {\"name\":\"base\"}.");
				return;
			}
			std::size_t count = 0;
			Json::Value doc = BuildHistoryDoc(world, count);
			m_historyDocs[name] = doc;
			m_historyHashes[name] = doc["hash"].asString();
			m_historyFrames[name] = m_frame;
			Json::Value result;
			result["name"] = name;
			result["entities"] = Json::Value::UInt64(count);
			result["hash"] = doc["hash"];
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "history.restore")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("name", "").asString();
			auto it = m_historyDocs.find(name);
			if (!world || it == m_historyDocs.end())
			{
				WriteError(id, "invalid_params", "unknown snapshot '" + name + "'", "Capture it first.");
				return;
			}
			const std::size_t restored = RestoreHistoryDoc(world, it->second);
			const std::string hash = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			Json::Value result;
			result["name"] = name;
			result["restored"] = Json::Value::UInt64(restored);
			result["hash"] = hash;
			result["expected_hash"] = m_historyHashes[name];
			result["hash_match"] = hash == m_historyHashes[name];
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "history.list")
		{
			Json::Value list(Json::arrayValue);
			for (const auto& [name, doc] : m_historyDocs)
			{
				Json::Value v;
				v["name"] = name;
				v["frame"] = Json::Value::Int64(m_historyFrames[name]);
				v["hash"] = m_historyHashes[name];
				v["entities"] = Json::Value::UInt64(doc["entities"].size());
				list.append(v);
			}
			Json::Value result;
			result["snapshots"] = list;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "hook.set")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			m_hookCode = params.get("code", "").asString();
			if (m_hookCode.empty())
			{
				WriteError(id, "invalid_params", "code is required", "Send {\"code\":\"return true\"}.");
				return;
			}
			Json::Value result;
			result["installed"] = true;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "hook.clear")
		{
			m_hookCode.clear();
			m_vetoOnce = false;
			WriteMutatingResult(id, Json::Value(true), method,
			                    request.get("params", Json::Value(Json::objectValue)), "");
			AfterCompleted();
			return;
		}

		if (method == "memory.track")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const bool enabled = params.get("enabled", true).asBool();
			MemoryManager::EnableSiteTracking(enabled);
			Json::Value result;
			result["enabled"] = enabled;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "memory.sites")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::size_t limit = std::min<std::uint64_t>(params.get("limit", 20).asUInt64(), 200);
			Json::Value sites(Json::arrayValue);
			for (const auto& site : MemoryManager::GetAllocationSites())
			{
				if (sites.size() >= limit) break;
				Json::Value v;
				Json::Value frames(Json::arrayValue);
				for (void* frame : site.frames)
				{
					char buf[32];
					std::snprintf(buf, sizeof(buf), "%p", frame);
					frames.append(buf);
				}
				v["frames"] = frames;
				v["allocations"] = Json::Value::UInt64(site.allocations);
				v["bytes"] = Json::Value::UInt64(site.bytes);
				sites.append(v);
			}
			Json::Value result;
			result["tracking"] = MemoryManager::SiteTrackingEnabled();
			result["sites"] = sites;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "memory.check")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const long long frames = params.get("frames", 0).asInt64();
			if (frames <= 0 || frames > 10000)
			{
				WriteError(id, "invalid_params", "frames must be in [1, 10000]",
				           "Send {\"frames\": N}.");
				return;
			}
			if (m_stepActive)
			{
				WriteError(id, "busy", "a step is already running", "Wait for the previous step.");
				return;
			}
			m_memoryCheck = true;
			m_memoryBefore = MemoryManager::GetCurrentManagedMemory();
			m_stepFrames = frames;
			m_stepRemaining = frames;
			m_stepFrames = frames;
			m_stepActive = true;
			m_stepId = id;
			m_stepParams = params;
			Engine::SetFrameTimeOverride(1.0 / 60.0);
			Engine::SetPaused(false);
			return;
		}

		if (method == "lua.eval")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string code = params.get("code", "").asString();
			if (code.empty())
			{
				WriteError(id, "invalid_params", "code is required",
				           "Send {\"code\":\"return 1+1\"}.");
				return;
			}
			const int limit = std::max(100, std::min(10000000, params.get("limit", 100000).asInt()));
			g_luaSteps = limit;
			lua_State* L = luaL_newstate();
			luaL_requiref(L, "_G", luaopen_base, 1); lua_pop(L, 1);
			luaL_requiref(L, "math", luaopen_math, 1); lua_pop(L, 1);
			luaL_requiref(L, "string", luaopen_string, 1); lua_pop(L, 1);
			luaL_requiref(L, "table", luaopen_table, 1); lua_pop(L, 1);
			lua_sethook(L, LuaLimitHook, LUA_MASKCOUNT, 1000);

			int rc = luaL_loadstring(L, code.c_str());
			if (rc == LUA_OK) rc = lua_pcall(L, 0, 1, 0);
			if (rc != LUA_OK)
			{
				const char* msg = lua_tostring(L, -1);
				const std::string error = msg ? msg : "lua error";
				lua_close(L);
				WriteError(id, "lua_error", error,
				           "Sandbox exposes base/math/string/table only, with an instruction limit.");
				return;
			}
			Json::Value result;
			const int top = lua_gettop(L);
			if (top == 0 || lua_isnil(L, -1))
			{
				result["result"] = Json::Value();
			}
			else if (lua_isboolean(L, -1))
			{
				result["result"] = lua_toboolean(L, -1) != 0;
			}
			else if (lua_isnumber(L, -1))
			{
				result["result"] = lua_tonumber(L, -1);
			}
			else if (lua_isstring(L, -1))
			{
				result["result"] = lua_tostring(L, -1);
			}
			else
			{
				size_t len = 0;
				const char* text = luaL_tolstring(L, -1, &len);
				result["result"] = text ? std::string(text, len) : "<value>";
			}
			lua_close(L);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "light.profile")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("name", "").asString();
			float factor = 1.0f;
			if (name == "day") factor = 1.0f;
			else if (name == "dusk") factor = 0.5f;
			else if (name == "night") factor = 0.15f;
			else
			{
				WriteError(id, "invalid_params", "unknown lighting profile '" + name + "'",
				           "Use day, dusk or night.");
				return;
			}
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world loaded", "Wait for asset loading.");
				return;
			}
			std::size_t changed = 0;
			for (const auto& e : world->CanonicalEntityView())
			{
				auto light = world->GetComponent<LightCom>(e);
				if (!light.Valid()) continue;
				light->attenuation.w = factor;
				++changed;
			}
			Json::Value result;
			result["profile"] = name;
			result["intensity"] = factor;
			result["lights"] = Json::Value::UInt64(changed);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "light.intensity")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			auto light = (world && e.Valid() && world->HasEntity(e))
				? world->GetComponent<LightCom>(e) : ComponentDecorator<LightCom>();
			if (!light.Valid())
			{
				WriteError(id, "invalid_patch", "entity has no LightCom",
				           "Use scene.find {component:\"LightCom\"} to list lights.");
				return;
			}
			const float value = params.get("value", 1.0f).asFloat();
			light->attenuation.w = value;
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			result["intensity"] = value;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "render.validate")
		{
			Json::Value issues(Json::arrayValue);
			auto add = [&](const char* pass, const char* resource, const std::string& message)
			{
				Json::Value issue;
				issue["pass"] = pass;
				issue["resource"] = resource;
				issue["message"] = message;
				issues.append(issue);
			};
			if (Renderer3D::s_Data.enable_taa && Renderer3D::s_Data.enable_fxaa)
				add("post", "aa", "TAA and FXAA are mutually exclusive");
			if (Renderer3D::s_Data.enable_wireframe && Renderer3D::s_Data.enable_taa)
				add("post", "taa", "TAA history is undefined for wireframe rendering");
			if (Renderer3D::s_Data.enable_shadow)
			{
				GameWorld* world = GameWorld::GetCurrent();
				std::size_t lights = 0;
				if (world)
				{
					for (const auto& e : world->CanonicalEntityView())
						if (world->GetComponent<LightCom>(e).Valid()) ++lights;
				}
				if (lights == 0) add("shadow", "LightCom", "shadows enabled but no light exists");
			}
			Json::Value result;
			result["ok"] = issues.empty();
			result["issues"] = issues;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "shader.compile")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string stage = params.get("stage", "").asString();
			const std::string source = params.get("source", "").asString();
			GLenum type = 0;
			if (stage == "vertex") type = GL_VERTEX_SHADER;
			else if (stage == "fragment") type = GL_FRAGMENT_SHADER;
			else if (stage == "compute") type = GL_COMPUTE_SHADER;
			if (type == 0 || source.empty())
			{
				WriteError(id, "invalid_params", "stage and source are required",
				           "stage is vertex, fragment or compute.");
				return;
			}
			GLuint shader = glCreateShader(type);
			const char* src = source.c_str();
			glShaderSource(shader, 1, &src, nullptr);
			glCompileShader(shader);
			GLint ok = 0;
			glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
			GLint logLen = 0;
			glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
			std::string log;
			if (logLen > 1)
			{
				std::vector<char> buf(static_cast<std::size_t>(logLen));
				glGetShaderInfoLog(shader, logLen, nullptr, buf.data());
				log.assign(buf.data());
			}
			glDeleteShader(shader);
			Json::Value errors(Json::arrayValue);
			std::stringstream lines(log);
			std::string line;
			while (std::getline(lines, line))
			{
				// GLSL logs vary: "0:12(3): error ..." or "0(2) : error ..."
				std::size_t lp = line.find('(');
				std::size_t rp = lp == std::string::npos ? std::string::npos : line.find(')', lp);
				std::size_t firstColon = line.find(':');
				try
				{
					Json::Value err;
					if (lp != std::string::npos && rp != std::string::npos)
					{
						err["line"] = std::stoi(line.substr(lp + 1, rp - lp - 1));
						std::string message = line.substr(rp + 1);
						const auto colon = message.find(':');
						if (colon != std::string::npos) message = message.substr(colon + 1);
						err["message"] = message;
						errors.append(err);
					}
					else if (firstColon != std::string::npos)
					{
						const auto second = line.find(':', firstColon + 1);
						if (second == std::string::npos) continue;
						err["line"] = std::stoi(line.substr(firstColon + 1, second - firstColon - 1));
						err["message"] = line.substr(second + 1);
						errors.append(err);
					}
				}
				catch (...) {}
			}
			Json::Value result;
			result["ok"] = ok != 0;
			result["stage"] = stage;
			result["log"] = log;
			result["errors"] = errors;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "material.get")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			auto scene = (world && e.Valid() && world->HasEntity(e)) ? world->GetComponent<Scene3DCom>(e) : ComponentDecorator<Scene3DCom>();
			auto data = scene.Valid() ? scene->GetSceneData(false) : nullptr;
			if (!data)
			{
				WriteError(id, "invalid_patch", "entity has no loaded scene node", "Pick a prefab entity.");
				return;
			}
			Json::Value materials(Json::arrayValue);
			data->ModifyAllMaterial([&](Material* m)
			{
				Json::Value v;
				v["kd"] = Json::Value(Json::arrayValue);
				v["kd"].append(m->Kd.x); v["kd"].append(m->Kd.y); v["kd"].append(m->Kd.z);
				v["alpha"] = m->alpha;
				v["metallic"] = m->metallic;
				v["roughness"] = m->roughness;
				v["emissive"] = m->emissive;
				materials.append(v);
			});
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			result["materials"] = materials;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "material.graph")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			if (!world || !e.Valid() || !world->HasEntity(e) || !params["graph"].isObject())
			{
				WriteError(id, "invalid_params", "entity and a graph object are required",
				           "Send {\"entity\":5,\"graph\":{\"kd\":[0,1,0]}}.");
				return;
			}
			auto scene = world->GetComponent<Scene3DCom>(e);
			auto data = scene.Valid() ? scene->GetSceneData(false) : nullptr;
			if (!data)
			{
				WriteError(id, "invalid_patch", "entity has no loaded scene node",
				           "Pick a prefab entity.");
				return;
			}
			const Json::Value graph = params["graph"];
			std::size_t applied = 0;
			if (graph["nodes"].isArray())
			{
				struct Param { std::string name; Json::Value value; };
				std::vector<Param> paramsToApply;
				for (const auto& node : graph["nodes"])
				{
					const int nodeId = node.get("id", -1).asInt();
					const std::string param = node.get("param", "").asString();
					const Json::Value value = node["value"];
					const bool validParam = param == "kd" || param == "alpha" || param == "metallic"
					                     || param == "roughness" || param == "emissive";
					const bool validValue = (param == "kd" && value.isArray() && value.size() == 3)
					                     || ((param == "alpha" || param == "metallic" || param == "roughness") && value.isNumeric())
					                     || (param == "emissive" && value.isBool());
					if (nodeId < 0 || !validParam || !validValue)
					{
						WriteError(id, "invalid_params",
						           "node " + std::to_string(nodeId) + " port '" + param + "' is invalid",
						           "Use params kd[3], alpha/metallic/roughness(number), emissive(bool).");
						return;
					}
					paramsToApply.push_back({param, value});
				}
				if (graph["edges"].isArray())
				{
					for (const auto& edge : graph["edges"])
					{
						const int from = edge.get("from", -1).asInt();
						const int to = edge.get("to", -1).asInt();
						if (from < 0 || to < 0 || from >= static_cast<int>(paramsToApply.size())
						    || to >= static_cast<int>(paramsToApply.size()))
						{
							WriteError(id, "invalid_params",
							           "edge references a missing node (" + std::to_string(from)
							           + " -> " + std::to_string(to) + ")",
							           "Edges must connect existing node indices.");
							return;
						}
					}
				}
				data->ModifyAllMaterial([&](Material* m)
				{
					for (const auto& p : paramsToApply)
					{
						if (p.name == "kd") m->Kd = Vec3f(p.value[0].asFloat(), p.value[1].asFloat(), p.value[2].asFloat());
						else if (p.name == "alpha") m->alpha = p.value.asFloat();
						else if (p.name == "metallic") m->metallic = p.value.asFloat();
						else if (p.name == "roughness") m->roughness = p.value.asFloat();
						else if (p.name == "emissive") m->emissive = p.value.asBool();
					}
				});
				applied = paramsToApply.size();
			}
			const bool hasKd = graph["kd"].isArray() && graph["kd"].size() == 3;
			const bool hasAlpha = graph["alpha"].isNumeric();
			const bool hasMetallic = graph["metallic"].isNumeric();
			const bool hasRoughness = graph["roughness"].isNumeric();
			const bool hasEmissive = graph["emissive"].isBool();
			if (hasKd || hasAlpha || hasMetallic || hasRoughness || hasEmissive)
			{
				Vec3f color(.65f);
				if (hasKd) color = Vec3f(graph["kd"][0].asFloat(), graph["kd"][1].asFloat(), graph["kd"][2].asFloat());
				const float alpha = hasAlpha ? graph["alpha"].asFloat() : 1.0f;
				const float metallic = hasMetallic ? graph["metallic"].asFloat() : 0.5f;
				const float roughness = hasRoughness ? graph["roughness"].asFloat() : 0.5f;
				const bool emissive = hasEmissive && graph["emissive"].asBool();
				data->ModifyAllMaterial([=](Material* m)
				{
					if (hasKd) m->Kd = color;
					if (hasAlpha) m->alpha = alpha;
					if (hasMetallic) m->metallic = metallic;
					if (hasRoughness) m->roughness = roughness;
					if (hasEmissive) m->emissive = emissive;
				});
				applied = static_cast<std::size_t>(hasKd) + hasAlpha + hasMetallic + hasRoughness + hasEmissive;
			}
			if (applied == 0)
			{
				WriteError(id, "invalid_params", "graph has no supported parameters",
				           "Supported: kd [r,g,b], alpha, metallic, roughness, emissive.");
				return;
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			result["applied"] = Json::Value::UInt64(applied);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "material.color")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			if (!world || !e.Valid() || !world->HasEntity(e) || !params["color"].isArray()
			    || params["color"].size() != 3)
			{
				WriteError(id, "invalid_params", "entity and color[3] are required",
				           "Send {\"entity\":5,\"color\":[1,0,0]}.");
				return;
			}
			auto scene = world->GetComponent<Scene3DCom>(e);
			auto data = scene.Valid() ? scene->GetSceneData(false) : nullptr;
			if (!data)
			{
				WriteError(id, "invalid_patch", "entity has no loaded scene node",
				           "Pick an entity with a prefab/mesh.");
				return;
			}
			const Vec3f color(params["color"][0].asFloat(), params["color"][1].asFloat(),
			                  params["color"][2].asFloat());
			data->ModifyAllMaterial([color](Material* m) { m->Kd = color; });
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			Json::Value c(Json::arrayValue); c.append(color.x); c.append(color.y); c.append(color.z);
			result["color"] = c;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "render.state")
		{
			Json::Value result;
			result["deferred_shading"] = Renderer3D::s_Data.enable_deferredShading;
			result["reverse_z"] = Renderer3D::s_Data.enable_reverse_z;
			result["shadow"] = Renderer3D::s_Data.enable_shadow;
			result["fxaa"] = Renderer3D::s_Data.enable_fxaa;
			result["taa"] = Renderer3D::s_Data.enable_taa;
			result["wireframe"] = Renderer3D::s_Data.enable_wireframe;
			result["bounding_volume"] = Renderer3D::s_Data.enable_drawingBoundingVolume;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "render.set")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string feature = params.get("feature", "").asString();
			const bool enabled = params.get("enabled", false).asBool();
			bool* target = nullptr;
			if (feature == "deferred_shading") target = &Renderer3D::s_Data.enable_deferredShading;
			else if (feature == "reverse_z") target = &Renderer3D::s_Data.enable_reverse_z;
			else if (feature == "shadow") target = &Renderer3D::s_Data.enable_shadow;
			else if (feature == "fxaa") target = &Renderer3D::s_Data.enable_fxaa;
			else if (feature == "taa") target = &Renderer3D::s_Data.enable_taa;
			else if (feature == "wireframe") target = &Renderer3D::s_Data.enable_wireframe;
			else if (feature == "bounding_volume") target = &Renderer3D::s_Data.enable_drawingBoundingVolume;
			if (!target)
			{
				WriteError(id, "invalid_params", "unknown renderer feature '" + feature + "'",
				           "Use render.state to list features.");
				return;
			}
			*target = enabled;
			Json::Value result;
			result["feature"] = feature;
			result["enabled"] = enabled;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "input.key")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const int key = params.get("key", -1).asInt();
			const std::string action = params.get("action", "tap").asString();
			if (key < 0 || key > 512)
			{
				WriteError(id, "invalid_params", "key must be in [0, 512]",
				           "Use GLFW key codes (e.g. F1=290, W=87).");
				return;
			}
			auto input = InputManager::GetInstance();
			if (action == "release")
			{
				input->UpdateKeyboardState(key, false, false);
			}
			else if (action == "press" || action == "tap")
			{
				input->UpdateKeyboardState(key, true, false);
				input->InjectKeyTrigger(key);
				if (action == "tap")
				{
					m_autoReleaseKeys.push_back(key);
					// The key must be held across an updated frame, otherwise a
					// paused frame releases it before any system sees it.
					m_autoReleaseRestorePaused = Engine::GetPaused();
					Engine::SetFrameTimeOverride(0.0);
					Engine::SetPaused(false);
				}
			}
			else
			{
				WriteError(id, "invalid_params", "unknown action '" + action + "'",
				           "Use tap, press or release.");
				return;
			}
			Json::Value result;
			result["key"] = key;
			result["action"] = action;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "input.state")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const int key = params.get("key", 0).asInt();
			auto input = InputManager::GetInstance();
			Json::Value result;
			result["key"] = key;
			result["pressed"] = input->IsKeyPressed(key);
			result["triggered"] = input->IsKeyTriggered(key);
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "input.mouse")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const float x = params.get("x", 0.0f).asFloat();
			const float y = params.get("y", 0.0f).asFloat();
			InputManager::GetInstance()->UpdateCursorPosition(x, y);
			Json::Value result;
			result["x"] = x;
			result["y"] = y;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "entity.instantiate")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string prefab = params.get("prefab", params.get("name", "")).asString();
			const std::string instanceName = params.isMember("prefab")
				? params.get("name", "").asString() : prefab;
			if (!world || prefab.empty())
			{
				WriteError(id, "invalid_params", "name is required and a world must be loaded",
				           "Pass a loaded scene-node name (see engine.quit logs or asset archetypes).");
				return;
			}
			auto resources = ResourceManager<Scene3DNode>::GetInstance();
			if (m_maxEntities > 0 && world->CanonicalEntityView().size() >= m_maxEntities)
			{
				WriteError(id, "resource_limit", "entity limit reached",
				           "Raise max_entities with limits.set or delete entities.");
				return;
			}
			std::string usedPrefab = prefab;
			bool placeholder = false;
			if (!resources->Has(prefab))
			{
				if (!params.get("placeholder", false).asBool())
				{
					WriteError(id, "unknown_prefab", "scene node '" + prefab + "' is not loaded",
					           "Use a name loaded from the scene or pass {\"placeholder\":true}.");
					return;
				}
				usedPrefab = resources->Has("sphere") ? "sphere" : "";
				placeholder = true;
				if (usedPrefab.empty())
				{
					WriteError(id, "unknown_prefab", "no placeholder scene node is loaded",
					           "Load a fallback prefab or use entity.spawn.");
					return;
				}
			}
			const EntityType type = static_cast<EntityType>(params.get("type", 2).asUInt());
			const bool addToRoot = params.get("add_to_root", true).asBool();
			auto decorator = world->GenerateEntity3DNoCollision(type, true, addToRoot);
			Scene3DManager::GetInstance()->LoadSceneNodeToEntity(decorator, usedPrefab);
			const Entity e = decorator.GetEntity();
			if (!instanceName.empty())
			{
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) n->SetName(instanceName);
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			result["prefab"] = usedPrefab;
			result["name"] = instanceName;
			result["placeholder"] = placeholder;
			if (params["position"].isArray())
			{
				const auto pos = Vec3f(params["position"][0].asFloat(), params["position"][1].asFloat(),
				                       params["position"][2].asFloat());
				if (auto t = world->GetComponent<Transform3DCom>(e); t.Valid()) t->SetGlobalPos(pos);
				Json::Value pj(Json::arrayValue); pj.append(pos.x); pj.append(pos.y); pj.append(pos.z);
				result["position"] = pj;
			}
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "entity.spawn")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			if (m_maxEntities > 0 && GameWorld::GetCurrent()
			    && GameWorld::GetCurrent()->CanonicalEntityView().size() >= m_maxEntities)
			{
				WriteError(id, "resource_limit", "entity limit reached",
				           "Raise max_entities with limits.set or delete entities.");
				return;
			}
			Json::Value result;
			std::string error, hint;
			if (!SpawnOp(GameWorld::GetCurrent(), params, result, error, hint))
			{
				WriteError(id, error.find("singleton") != std::string::npos ? "invalid_params" : "engine_not_ready",
				           error, hint);
				return;
			}
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "overlay.text" || method == "overlay.entity")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string text = params.get("text", "").asString();
			if (text.empty())
			{
				WriteError(id, "invalid_params", "text is required", "Send {\"text\":\"label\"}.");
				return;
			}
			float x = params.get("x", 20.0f).asFloat();
			float y = params.get("y", 20.0f).asFloat();
			if (method == "overlay.entity")
			{
				GameWorld* world = GameWorld::GetCurrent();
				const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
				if (!world || !e.Valid() || !world->HasEntity(e))
				{
					WriteError(id, "unknown_entity", "entity not found", "Use scene.snapshot.");
					return;
				}
				auto transform = world->GetComponent<Transform3DCom>(e);
				Entity cameraEntity;
				for (const auto& ce : world->CanonicalEntityView())
					if (static_cast<std::uint32_t>(ce.m_type) == static_cast<std::uint32_t>(EngineEntityType::EDITOR_CAMERA))
					{ cameraEntity = ce; break; }
				auto cam = cameraEntity.Valid() ? world->GetComponent<PerspectiveCameraCom>(cameraEntity) : ComponentDecorator<PerspectiveCameraCom>();
				if (!transform.Valid() || !cam.Valid() || !Engine::GetWindow())
				{
					WriteError(id, "engine_not_ready", "need a transform and editor camera",
					           "Load the demo scene first.");
					return;
				}
				const Vec3f pos = transform->GetGlobalPos();
				const Mat4 vp = cam->GetCamera()->GetViewProjectionMatrix();
				const Vec4f clip = vp * Vec4f(pos, 1.0f);
				if (clip.w <= 0.0001f)
				{
					WriteError(id, "invalid_params", "entity is behind the camera", "Pick a visible entity.");
					return;
				}
				const float ndcX = clip.x / clip.w;
				const float ndcY = clip.y / clip.w;
				const float w = static_cast<float>(Engine::GetWindow()->GetWidth());
				const float h = static_cast<float>(Engine::GetWindow()->GetHeight());
				x = (ndcX * 0.5f + 0.5f) * w;
				y = (1.0f - (ndcY * 0.5f + 0.5f)) * h;
				if (params["offset"].isArray() && params["offset"].size() == 2)
				{
					x += params["offset"][0].asFloat();
					y += params["offset"][1].asFloat();
				}
			}
			OverlayText item;
			item.text = text;
			item.x = x;
			item.y = y;
			item.scale = params.get("scale", 2.0f).asFloat();
			item.r = 255; item.g = 255; item.b = 255;
			if (params["color"].isArray() && params["color"].size() == 3)
			{
				item.r = static_cast<unsigned char>(params["color"][0].asUInt());
				item.g = static_cast<unsigned char>(params["color"][1].asUInt());
				item.b = static_cast<unsigned char>(params["color"][2].asUInt());
			}
			item.frames = std::max(1, std::min(600, params.get("frames", 60).asInt()));
			m_overlayTexts.push_back(item);
			Json::Value result;
			result["text"] = text;
			result["x"] = x;
			result["y"] = y;
			result["frames"] = item.frames;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "overlay.clear")
		{
			m_overlayTexts.clear();
			WriteMutatingResult(id, Json::Value(true), method,
			                    request.get("params", Json::Value(Json::objectValue)), "");
			AfterCompleted();
			return;
		}

		if (method == "debug.lines")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Json::Value lines = params.get("lines", Json::Value(Json::arrayValue));
			if (!lines.isArray() || lines.empty())
			{
				WriteError(id, "invalid_params", "lines must be a non-empty array",
				           "Send {\"lines\":[{\"from\":[x,y],\"to\":[x,y],\"color\":[r,g,b]}]}.");
				return;
			}
			m_debugLines.clear();
			for (const auto& l : lines)
			{
				if (!l["from"].isArray() || !l["to"].isArray()) continue;
				DebugLine d{};
				d.x0 = l["from"][0].asFloat(); d.y0 = l["from"][1].asFloat();
				d.x1 = l["to"][0].asFloat(); d.y1 = l["to"][1].asFloat();
				d.r = 1.0f; d.g = 1.0f; d.b = 1.0f;
				if (l["color"].isArray() && l["color"].size() == 3)
				{
					d.r = l["color"][0].asFloat() / 255.0f;
					d.g = l["color"][1].asFloat() / 255.0f;
					d.b = l["color"][2].asFloat() / 255.0f;
				}
				m_debugLines.push_back(d);
			}
			m_debugFrames = std::max(1, std::min(600, params.get("frames", 60).asInt()));
			Json::Value result;
			result["lines"] = Json::Value::UInt64(m_debugLines.size());
			result["frames"] = m_debugFrames;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "debug.clear")
		{
			m_debugLines.clear();
			m_debugFrames = 0;
			WriteMutatingResult(id, Json::Value(true), method,
			                    request.get("params", Json::Value(Json::objectValue)), "");
			AfterCompleted();
			return;
		}

		if (method == "scene.bounds")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			if (!world || !e.Valid() || !world->HasEntity(e))
			{
				WriteError(id, "unknown_entity", "entity not found", "Use scene.snapshot.");
				return;
			}
			auto transform = world->GetComponent<Transform3DCom>(e);
			if (!transform.Valid())
			{
				WriteError(id, "invalid_patch", "entity has no Transform3DCom",
				           "Pick a 3D entity.");
				return;
			}
			Json::Value issues(Json::arrayValue);
			const Vec3f pos = transform->GetGlobalPos();
			const Vec3f scale = transform->GetGlobalScale();
			for (float v : {pos.x, pos.y, pos.z})
				if (!std::isfinite(v)) issues.append("position not finite");
			for (float v : {scale.x, scale.y, scale.z})
			{
				if (!std::isfinite(v)) issues.append("scale not finite");
				else if (v == 0.0f) issues.append("scale component is zero");
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			Json::Value pj(Json::arrayValue); pj.append(pos.x); pj.append(pos.y); pj.append(pos.z);
			result["position"] = pj;
			if (auto body = world->GetComponent<Body3DCom>(e); body.Valid())
			{
				if (auto aabb = std::dynamic_pointer_cast<AABB>(body->GetBoundingVolume()); aabb)
				{
					const Vec3f mn = aabb->GetMin(), mx = aabb->GetMax();
					if (mn.x > mx.x || mn.y > mx.y || mn.z > mx.z) issues.append("AABB min exceeds max");
					if (!std::isfinite(mn.x) || !std::isfinite(mx.x)) issues.append("AABB not finite");
					Json::Value a(Json::arrayValue), b(Json::arrayValue);
					a.append(mn.x); a.append(mn.y); a.append(mn.z);
					b.append(mx.x); b.append(mx.y); b.append(mx.z);
					result["min"] = a;
					result["max"] = b;
					result["radius"] = aabb->GetRadius();
				}
			}
			result["valid"] = issues.empty();
			result["issues"] = issues;
			if (params.get("strict", false).asBool() && !issues.empty())
			{
				ENGINE_EXCEPT(L"Bounds check failed for entity "
				              + std::to_wstring(e.m_id)
				              + L": invalid transform/AABB bounds");
			}
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "scene.check_refs")
		{
			GameWorld* world = GameWorld::GetCurrent();
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world loaded", "Wait for asset loading.");
				return;
			}
			Json::Value issues(Json::arrayValue);
			std::size_t checked = 0;
			for (const auto& e : world->CanonicalEntityView())
			{
				++checked;
				auto add = [&](const char* kind, std::uint32_t target)
				{
					if (issues.size() >= 100) return;
					Json::Value issue;
					issue["source"] = Json::Value::UInt(e.m_id);
					issue["target"] = Json::Value::UInt(target);
					issue["kind"] = kind;
					issues.append(issue);
				};
				if (auto parent = world->GetComponent<ParentCom>(e); parent.Valid())
				{
					const Entity p = parent->GetParent();
					if (p.Valid() && !world->HasEntity(p)) add("parent_missing", p.m_id);
				}
				if (auto children = world->GetComponent<ChildrenCom>(e); children.Valid())
				{
					std::set<std::uint32_t> seen;
					for (const auto& child : children->GetChildren())
					{
						if (!world->HasEntity(child)) add("child_missing", child.m_id);
						else if (!seen.insert(child.m_id).second) add("child_duplicate", child.m_id);
					}
				}
			}
			Json::Value result;
			result["ok"] = issues.empty();
			result["checked"] = Json::Value::UInt64(checked);
			result["issues"] = issues;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "debug.orphan")
		{
			if (!m_grantedDestructive)
			{
				WriteError(id, "permission_denied", "destructive tier not granted",
				           "Call session.grant {tier:\"destructive\"} first.");
				return;
			}
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			if (!world || !e.Valid() || !world->HasEntity(e))
			{
				WriteError(id, "unknown_entity", "entity not found", "Use scene.snapshot.");
				return;
			}
			world->RemoveEntity(e); // intentionally leaves any parent's child list dangling
			Json::Value result;
			result["orphaned"] = Json::Value::UInt(e.m_id);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "scene.count" || method == "scene.find")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("component", "").asString();
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world loaded", "Wait for asset loading.");
				return;
			}
			BitMaskSignature mask;
			if (name == "Transform3DCom") mask = BitMaskSignature::Create<Transform3DCom>();
			else if (name == "IDNameCom") mask = BitMaskSignature::Create<IDNameCom>();
			else if (name == "Scene3DCom") mask = BitMaskSignature::Create<Scene3DCom>();
			else if (name == "Body3DCom") mask = BitMaskSignature::Create<Body3DCom>();
			else if (name == "PerspectiveCameraCom") mask = BitMaskSignature::Create<PerspectiveCameraCom>();
			else if (name == "LightCom") mask = BitMaskSignature::Create<LightCom>();
			else if (name == "ParentCom") mask = BitMaskSignature::Create<ParentCom>();
			else if (name == "ChildrenCom") mask = BitMaskSignature::Create<ChildrenCom>();
			else
			{
				WriteError(id, "unknown_component", "component '" + name + "' is not indexed",
				           "Use a core component name (Transform3DCom, IDNameCom, Scene3DCom, ...).");
				return;
			}
			const auto start = std::chrono::steady_clock::now();
			const auto entities = world->EntityView(mask);
			const double ms = std::chrono::duration<double, std::milli>(
				std::chrono::steady_clock::now() - start).count();
			if (method == "scene.count")
			{
				Json::Value result;
				result["component"] = name;
				result["count"] = Json::Value::UInt64(entities.size());
				result["indexed"] = true;
				result["query_ms"] = ms;
				WriteResponse(id, result);
				AfterCompleted();
				return;
			}
			const std::size_t limit = std::min<std::uint64_t>(params.get("limit", 50).asUInt64(), 500);
			Json::Value ids(Json::arrayValue);
			for (std::size_t i = 0; i < entities.size() && i < limit; ++i)
				ids.append(Json::Value::UInt(entities[i].m_id));
			Json::Value result;
			result["component"] = name;
			result["entities"] = ids;
			result["indexed"] = true;
			result["query_ms"] = ms;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "scene.query")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world loaded",
				           "Wait for asset loading to finish.");
				return;
			}
			const bool isRay = params["origin"].isArray() && params["direction"].isArray();
			const Vec3f center = isRay ? Vec3f() : (params["center"].isArray()
				? Vec3f(params["center"][0].asFloat(), params["center"][1].asFloat(), params["center"][2].asFloat())
				: Vec3f());
			const float radius = params.get("radius", 10.0f).asFloat();
			const Vec3f origin = isRay ? Vec3f(params["origin"][0].asFloat(), params["origin"][1].asFloat(),
			                                   params["origin"][2].asFloat()) : Vec3f();
			Vec3f dir = isRay ? Vec3f(params["direction"][0].asFloat(), params["direction"][1].asFloat(),
			                          params["direction"][2].asFloat()) : Vec3f();
			if (glm::length(dir) > 0.0f) dir = dir / glm::length(dir);
			const float maxDistance = params.get("max_distance", 1000.0f).asFloat();
			const std::size_t limit = std::min<std::uint64_t>(params.get("limit", 20).asUInt64(), 200);

			struct Hit { std::uint32_t id; std::string name; float metric; Json::Value center; };
			std::vector<Hit> hits;
			const float pointThreshold = params.get("point_threshold", 0.5f).asFloat();
			for (const auto& e : world->CanonicalEntityView())
			{
				auto transform = world->GetComponent<Transform3DCom>(e);
				if (!transform.Valid()) continue;
				Vec3f aabbCenter = transform->GetGlobalPos();
				float shapeRadius = 0.0f;
				Vec3f mn = aabbCenter, mx = aabbCenter;
				bool hasBox = false;
				if (auto body = world->GetComponent<Body3DCom>(e); body.Valid())
				{
					if (auto aabb = std::dynamic_pointer_cast<AABB>(body->GetBoundingVolume()); aabb)
					{
						aabbCenter = aabb->GetCenter();
						shapeRadius = aabb->GetRadius();
						mn = aabb->GetMin();
						mx = aabb->GetMax();
						hasBox = true;
					}
				}
				float metric = 0.0f;
				bool hit = false;
				if (isRay)
				{
					if (hasBox)
					{
						float tmin = 0.0f, tmax = maxDistance;
						for (int axis = 0; axis < 3; ++axis)
						{
							const float d = axis == 0 ? dir.x : (axis == 1 ? dir.y : dir.z);
							const float o = axis == 0 ? origin.x : (axis == 1 ? origin.y : origin.z);
							const float lo = axis == 0 ? mn.x : (axis == 1 ? mn.y : mn.z);
							const float hi = axis == 0 ? mx.x : (axis == 1 ? mx.y : mx.z);
							if (std::abs(d) < 1e-6f)
							{
								if (o < lo || o > hi) { hit = false; break; }
								continue;
							}
							float t1 = (lo - o) / d;
							float t2 = (hi - o) / d;
							if (t1 > t2) std::swap(t1, t2);
							tmin = std::max(tmin, t1);
							tmax = std::min(tmax, t2);
							hit = tmin <= tmax;
							if (!hit) break;
						}
						metric = tmin;
					}
					else
					{
						const Vec3f rel = aabbCenter - origin;
						const float t = std::max(0.0f, glm::dot(rel, dir));
						if (t <= maxDistance)
						{
							const Vec3f closest = origin + dir * t;
							const float off = glm::length(aabbCenter - closest);
							hit = off <= pointThreshold;
							metric = t;
						}
					}
				}
				else
				{
					const float d = glm::length(aabbCenter - center);
					metric = d;
					hit = d <= radius + shapeRadius;
				}
				if (!hit) continue;
				Hit h;
				h.id = e.m_id;
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) h.name = n->GetName();
				h.metric = metric;
				Json::Value c(Json::arrayValue); c.append(aabbCenter.x); c.append(aabbCenter.y); c.append(aabbCenter.z);
				h.center = c;
				hits.push_back(h);
			}
			std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.metric < b.metric; });
			Json::Value results(Json::arrayValue);
			for (std::size_t i = 0; i < hits.size() && i < limit; ++i)
			{
				Json::Value r;
				r["entity"] = Json::Value::UInt(hits[i].id);
				r["name"] = hits[i].name;
				r[isRay ? "distance" : "distance"] = hits[i].metric;
				r["center"] = hits[i].center;
				results.append(r);
			}
			Json::Value result;
			result["mode"] = isRay ? "ray" : "sphere";
			result["count"] = Json::Value::UInt64(hits.size());
			result["results"] = results;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "entity.find_name")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("name", "").asString();
			if (!world || name.empty())
			{
				WriteError(id, "invalid_params", "name is required and a world must be loaded", "Send {\"name\":\"Floor\"}.");
				return;
			}
			Entity found;
			for (const auto& e : world->CanonicalEntityView())
			{
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid() && n->GetName() == name)
				{ found = e; break; }
			}
			if (!found.Valid())
			{
				WriteError(id, "unknown_entity", "no entity named '" + name + "'", "Use scene.snapshot to list names.");
				return;
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(found.m_id);
			result["name"] = name;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "entity.unpack")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			auto scene = (world && e.Valid() && world->HasEntity(e)) ? world->GetComponent<Scene3DCom>(e) : ComponentDecorator<Scene3DCom>();
			auto data = scene.Valid() ? scene->GetSceneData(false) : nullptr;
			if (!data)
			{
				WriteError(id, "invalid_patch", "entity has no scene node", "Pick an instantiated prefab entity.");
				return;
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			result["prefab"] = data->Name();
			result["unpacked"] = true;
			result["note"] = "instances are independent copies; no live prefab link exists";
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "entity.reparent")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			Entity child = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			Entity parent = world ? world->GetEntityFromID(params.get("parent", 0).asUInt()) : Entity();
			if (!world || !child.Valid() || !parent.Valid() || !world->HasEntity(child) || !world->HasEntity(parent))
			{
				WriteError(id, "unknown_entity", "entity and parent must exist",
				           "Use scene.snapshot to list entity ids.");
				return;
			}
			// Cycle check: walk the prospective parent's ancestors.
			for (Entity walk = parent; walk.Valid() && world->HasEntity(walk);)
			{
				if (walk.m_id == child.m_id)
				{
					WriteError(id, "invalid_params", "reparent would create a cycle",
					           "Choose a parent that is not a descendant of the entity.");
					return;
				}
				auto up = world->GetComponent<ParentCom>(walk);
				if (!up.Valid()) break;
				walk = up->GetParent();
			}
			Vec3f pos{}, scale{1.0f};
			bool hasTransform = false;
			if (auto t = world->GetComponent<Transform3DCom>(child); t.Valid())
			{
				pos = t->GetGlobalPos();
				scale = t->GetGlobalScale();
				hasTransform = true;
			}
			auto parentCom = world->GetComponent<ParentCom>(child);
			if (!parentCom.Valid())
			{
				WriteError(id, "invalid_patch", "entity has no ParentCom",
				           "Only scene-graph entities can be reparented.");
				return;
			}
			parentCom->SetParent(parent);
			if (hasTransform)
			{
				if (auto t = world->GetComponent<Transform3DCom>(child); t.Valid())
				{
					t->SetGlobalPos(pos);
					t->SetGlobalScale(scale);
				}
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(child.m_id);
			result["parent"] = Json::Value::UInt(parent.m_id);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "entity.info")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity e = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			if (!world || !e.Valid() || !world->HasEntity(e))
			{
				WriteError(id, "unknown_entity", "entity not found",
				           "Use scene.snapshot to list entity ids.");
				return;
			}
			Json::Value result;
			result["entity"] = Json::Value::UInt(e.m_id);
			if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) result["name"] = n->GetName();
			if (auto up = world->GetComponent<ParentCom>(e); up.Valid())
				result["parent"] = Json::Value::UInt(up->GetParent().m_id);
			Json::Value kids(Json::arrayValue);
			if (auto ch = world->GetComponent<ChildrenCom>(e); ch.Valid())
				for (const auto& kid : ch->GetChildren()) kids.append(Json::Value::UInt(kid.m_id));
			result["children"] = kids;
			if (auto t = world->GetComponent<Transform3DCom>(e); t.Valid())
			{
				const auto pos = t->GetGlobalPos();
				Json::Value p(Json::arrayValue); p.append(pos.x); p.append(pos.y); p.append(pos.z);
				result["position"] = p;
			}
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "entity.batch")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Json::Value ops = params.get("ops", Json::Value(Json::arrayValue));
			if (!ops.isArray() || ops.empty())
			{
				WriteError(id, "invalid_params", "ops must be a non-empty array",
				           "Send {\"ops\":[{\"op\":\"spawn\",...},{\"op\":\"delete\",...}]}.");
				return;
			}
			bool hasDelete = false;
			for (const auto& op : ops)
			{
				if (op.get("op", "").asString() == "delete") hasDelete = true;
				else if (op.get("op", "").asString() != "spawn")
				{
					WriteError(id, "invalid_params", "unknown op '" + op.get("op", "").asString() + "'",
					           "Batch ops are 'spawn' and 'delete'.");
					return;
				}
			}
			if (m_maxEntities > 0 && world)
			{
				std::size_t spawns = 0;
				for (const auto& op : ops) if (op.get("op", "").asString() == "spawn") ++spawns;
				if (world->CanonicalEntityView().size() + spawns > m_maxEntities)
				{
					WriteError(id, "resource_limit", "batch would exceed entity limit",
					           "Raise max_entities with limits.set or split the batch.");
					return;
				}
			}
			if (hasDelete && !m_grantedDestructive)
			{
				WriteError(id, "permission_denied", "batch contains deletes",
				           "Call session.grant {tier:\"destructive\"} first.");
				return;
			}
			Json::Value results(Json::arrayValue);
			std::size_t applied = 0, failed = 0;
			for (Json::ArrayIndex i = 0; i < ops.size(); ++i)
			{
				const Json::Value& op = ops[i];
				Json::Value entry;
				entry["index"] = Json::Value::UInt(i);
				entry["op"] = op.get("op", "").asString();
				Json::Value out;
				std::string error, hint, code;
				bool ok = false;
				if (entry["op"].asString() == "spawn")
				{
					ok = SpawnOp(world, op, out, error, hint);
					code = error.find("singleton") != std::string::npos ? "invalid_params" : "engine_not_ready";
				}
				else
				{
					ok = DeleteOp(world, op, out, code, error, hint);
				}
				entry["ok"] = ok;
				if (ok)
				{
					entry["result"] = out;
					++applied;
				}
				else
				{
					entry["error"] = ErrorCatalog::Make(code, error, hint);
					++failed;
				}
				results.append(entry);
			}
			Json::Value result;
			result["results"] = results;
			result["applied"] = Json::Value::UInt64(applied);
			result["failed"] = Json::Value::UInt64(failed);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "scene.delete")
		{
			const Json::Value delParams = request.get("params", Json::Value(Json::objectValue));
			const std::string delOwner = delParams.get("owner", m_sessionId).asString();
			if (delParams.isMember("selection"))
			{
				if (!m_grantedDestructive)
				{
					WriteError(id, "permission_denied", "destructive tier not granted",
					           "Call session.grant {tier:\"destructive\"} first.");
					return;
				}
				const std::string sel = delParams["selection"].asString();
				auto it = m_selections.find(sel);
				if (it == m_selections.end() || it->second.empty())
				{
					WriteError(id, "invalid_params", "selection '" + sel + "' is empty or unknown",
					           "Create it with selection.set.");
					return;
				}
				std::size_t total = 0;
				for (auto id : it->second)
				{
					Json::Value p;
					p["entity"] = Json::Value::UInt(id);
					p["mode"] = delParams.get("mode", "single");
					Json::Value out;
					std::string code, error, hint;
					if (!DeleteOp(GameWorld::GetCurrent(), p, out, code, error, hint))
					{
						WriteError(id, code, error, hint);
						return;
					}
					total += out.get("deleted_count", 0).asUInt64();
				}
				const std::size_t n = it->second.size();
				m_selections.erase(it);
				Json::Value result;
				result["deleted_entities"] = Json::Value::UInt64(n);
				result["deleted_count"] = Json::Value::UInt64(total);
				result["selection"] = sel;
				WriteMutatingResult(id, result, method, delParams, delParams.get("idempotency_key", "").asString());
				AfterCompleted();
				return;
			}
			if (auto it = m_leases.find(delParams.get("entity", 0).asUInt());
			    it != m_leases.end() && it->second != delOwner)
			{
				WriteError(id, "lease_conflict", "entity is leased by '" + it->second + "'",
				           "Release the lease or send the owning owner name.");
				return;
			}
			if (!m_grantedDestructive)
			{
				WriteError(id, "permission_denied", "destructive tier not granted",
				           "Call session.grant {tier:\"destructive\"} first.");
				return;
			}
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			Json::Value result;
			std::string code, error, hint;
			if (!DeleteOp(GameWorld::GetCurrent(), params, result, code, error, hint))
			{
				WriteError(id, code, error, hint);
				return;
			}
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "scene.patch")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string key = params.get("idempotency_key", "").asString();
			if (!key.empty())
			{
				if (auto it = m_idempotent.find(key); it != m_idempotent.end())
				{
					Json::Value cached = it->second;
					if (cached.isObject()) cached["replayed"] = true;
					WriteResponse(id, cached);
					return;
				}
			}
			const std::string owner = params.get("owner", m_sessionId).asString();
			LongMarch_Vector<ComponentRegistry::PatchOp> ops;
			std::string error, hint;
			if (!ComponentRegistry::ParseOps(params.get("ops", Json::Value(Json::arrayValue)), ops, error, hint))
			{
				WriteError(id, "invalid_params", error, hint);
				return;
			}
			for (const auto& op : ops)
			{
				if (auto it = m_leases.find(op.entityId); it != m_leases.end() && it->second != owner)
				{
					WriteError(id, "lease_conflict", "entity " + std::to_string(op.entityId)
					           + " is leased by '" + it->second + "'",
					           "Release the lease or send the owning owner name.");
					return;
				}
				if (!ComponentRegistry::Validate(world, op, error, hint))
				{
					WriteError(id, "invalid_patch", error, hint);
					return; // atomic: nothing applied
				}
			}
			for (const auto& op : ops)
			{
				ComponentRegistry::Apply(world, op);
			}
			const auto hash = WorldHasher::HashCurrentWorld();
			Json::Value result;
			result["applied"] = Json::Value::UInt(static_cast<unsigned>(ops.size()));
			result["hash"] = WorldHasher::ToHex(hash.hash);
			WriteMutatingResult(id, result, method, params, key);
			AfterCompleted();
			return;
		}

		if (method == "frame.compare")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const int tolerance = params.get("tolerance", 8).asInt();
			FrameCapture::CompareResult cmp;
			std::string error;
			if (!FrameCapture::ComparePng(params.get("a", "").asString(),
			                              params.get("b", "").asString(),
			                              tolerance, cmp, error))
			{
				WriteError(id, "invalid_params", error,
				           "Send {\"a\":\"captures/a.png\",\"b\":\"captures/b.png\"}.");
				return;
			}
			Json::Value result;
			result["width"] = cmp.width;
			result["height"] = cmp.height;
			result["changed_pixels"] = Json::Value::UInt64(cmp.changedPixels);
			result["percent"] = cmp.percent;
			result["tolerance"] = tolerance;
			Json::Value box;
			box["x0"] = cmp.x0; box["y0"] = cmp.y0;
			box["x1"] = cmp.x1; box["y1"] = cmp.y1;
			result["bounding_box"] = box;
			WriteResponse(id, result);
			return;
		}

		if (method == "asset.inspect")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string path = params.get("path", "").asString();
			std::string error;
			if (!ValidateRelativePath(path, error))
			{
				WriteError(id, "path_not_allowed", error, "Use a relative asset path.");
				return;
			}
			if (!fs::exists(fs::absolute(path)))
			{
				WriteError(id, "invalid_params", "file not found: " + path, "Check the path under the working directory.");
				return;
			}
			Assimp::Importer importer;
			const aiScene* scene = importer.ReadFile(fs::absolute(path).string(),
				aiProcess_Triangulate | aiProcess_JoinIdenticalVertices | aiProcess_ValidateDataStructure);
			if (!scene)
			{
				WriteError(id, "import_failed", importer.GetErrorString(),
				           "Check the file format and dependencies.");
				return;
			}
			std::function<std::size_t(const aiNode*)> countNodes = [&](const aiNode* node) -> std::size_t
			{
				if (!node) return 0;
				std::size_t n = 1;
				for (unsigned i = 0; i < node->mNumChildren; ++i) n += countNodes(node->mChildren[i]);
				return n;
			};
			Json::Value result;
			result["ok"] = true;
			result["path"] = fs::absolute(path).string();
			result["meshes"] = Json::Value::UInt(scene->mNumMeshes);
			result["materials"] = Json::Value::UInt(scene->mNumMaterials);
			result["animations"] = Json::Value::UInt(scene->mNumAnimations);
			result["nodes"] = Json::Value::UInt64(countNodes(scene->mRootNode));
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "asset.thumbnail")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const Entity target = world ? world->GetEntityFromID(params.get("entity", 0).asUInt()) : Entity();
			const std::string path = params.get("path", "").asString();
			std::string pathError;
			if (!world || !target.Valid() || !world->HasEntity(target)
			    || !ValidateRelativePath(path, pathError) || fs::path(path).extension() != ".png")
			{
				WriteError(id, "invalid_params", "entity and a relative .png path are required",
				           "Send {\"entity\":5,\"path\":\"captures/thumb.png\"}.");
				return;
			}
			auto scene = world->GetComponent<Scene3DCom>(target);
			if (!scene.Valid() || !scene->GetSceneData(false))
			{
				WriteError(id, "invalid_patch", "entity has no loaded scene node",
				           "Pick a prefab entity; use asset.validate to find empties.");
				return;
			}
			if (m_capturePending) { WriteError(id, "busy", "capture pending", "Wait for the previous capture."); return; }

			// Find the editor camera entity.
			Entity cameraEntity;
			for (const auto& e : world->CanonicalEntityView())
			{
				if (static_cast<std::uint32_t>(e.m_type) == static_cast<std::uint32_t>(EngineEntityType::EDITOR_CAMERA))
				{ cameraEntity = e; break; }
			}
			auto camTransform = cameraEntity.Valid() ? world->GetComponent<Transform3DCom>(cameraEntity) : ComponentDecorator<Transform3DCom>();
			auto camCom = cameraEntity.Valid() ? world->GetComponent<PerspectiveCameraCom>(cameraEntity) : ComponentDecorator<PerspectiveCameraCom>();
			if (!camTransform.Valid() || !camCom.Valid())
			{
				WriteError(id, "engine_not_ready", "editor camera not found", "Load the demo scene first.");
				return;
			}

			m_thumbHidden.clear();
			m_thumbnailCamera = cameraEntity;
			m_thumbCamPos = camTransform->GetGlobalPos();
			m_thumbCamRot = camTransform->GetGlobalRot();
			for (const auto& e : world->CanonicalEntityView())
			{
				auto s3 = world->GetComponent<Scene3DCom>(e);
				if (!s3.Valid()) continue;
				m_thumbHidden.emplace_back(e, s3->IsVisible());
				if (e.m_id != target.m_id) s3->SetVisiable(false);
			}
			// Keep the editor camera untouched (its controller owns orientation).
			// Place the target in front of the camera, aimed at the scene origin.
			const Vec3f camPos = camTransform->GetGlobalPos();
			Vec3f dir = Vec3f(0.0f) - camPos;
			if (glm::length(dir) < 1e-4f) dir = Vec3f(0.0f, 1.0f, 0.0f);
			dir = glm::normalize(dir);
			auto targetTransform = world->GetComponent<Transform3DCom>(target);
			m_thumbTarget = target;
			m_thumbTargetPos = targetTransform->GetGlobalPos();
			targetTransform->SetGlobalPos(camPos + dir * 4.0f);

			m_capturePath = path;
			m_capturePending = true;
			m_captureId = id;
			m_captureRestorePaused = Engine::GetPaused();
			m_thumbnailRestore = true;
			ImGuiDriver::SetSkipRender(true);
			FramerateController::GetInstance()->SetFrameLimiterEnabled(false);
			Window::SetSkipPresent(true);
			Engine::SetFrameTimeOverride(0.0);
			Engine::SetPaused(false);

			// Manifest is written immediately; the PNG is written after the frame.
			Json::Value manifest;
			manifest["entity"] = Json::Value::UInt(target.m_id);
			if (auto n = world->GetComponent<IDNameCom>(target); n.Valid()) manifest["name"] = n->GetName();
			manifest["path"] = fs::absolute(path).string();
			const fs::path manifestPath = fs::absolute(path + ".manifest.json");
			std::ofstream out(manifestPath);
			Json::StreamWriterBuilder writer;
			writer["indentation"] = "  ";
			out << Json::writeString(writer, manifest);
			return;
		}

		if (method == "capture.gpu")
		{
			// This Linux build is not launched under RenderDoc; report a structured
			// unsupported result instead of pretending a capture happened.
			const char* renderdoc = std::getenv("RENDERDOC_CAPTUREOPTS");
			WriteError(id, "capture_unsupported",
			           renderdoc ? "RenderDoc env detected but capture API is not wired"
			                     : "RenderDoc is not attached to this process",
			           "Launch the engine under RenderDoc or use frame.capture for PNG output.");
			return;
		}

		if (method == "frame.read")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			if (m_readPending || m_capturePending)
			{
				WriteError(id, "busy", "another frame read/capture is pending",
				           "Wait for the previous frame read/capture reply.");
				return;
			}
			m_readX = params.get("x", 0).asInt();
			m_readY = params.get("y", 0).asInt();
			m_readW = params.get("width", 0).asInt();
			m_readH = params.get("height", 0).asInt();
			if (m_readW <= 0 || m_readH <= 0)
			{
				WriteError(id, "invalid_params", "width and height must be positive",
				           "Send {\"x\":0,\"y\":0,\"width\":64,\"height\":64}.");
				return;
			}
			m_readPending = true;
			m_readId = id;
			m_readRestorePaused = Engine::GetPaused();
			FramerateController::GetInstance()->SetFrameLimiterEnabled(false);
			Window::SetSkipPresent(true);
			Engine::SetFrameTimeOverride(0.0);
			Engine::SetPaused(false);
			return;
		}

		if (method == "frame.capture")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			if (m_capturePending || m_readPending)
			{
				WriteError(id, "busy", "A capture/read is already pending",
				           "Wait for the previous frame.capture reply.");
				return;
			}
			m_capturePath = params.get("path", "captures/frame.png").asString();
			if (m_capturePath.empty())
			{
				WriteError(id, "invalid_params", "path is required",
				           "Send {\"path\":\"captures/frame.png\"}.");
				return;
			}
			m_capturePending = true;
			m_captureHasImage = false;
			m_captureError.clear();
			m_captureId = id;
			m_captureRestorePaused = Engine::GetPaused();
			FramerateController::GetInstance()->SetFrameLimiterEnabled(false);
			Window::SetSkipPresent(true);
			Engine::SetFrameTimeOverride(0.0);
			Engine::SetPaused(false);
			return; // replied from OnFrameEnd after the frame is presented
		}

		if (method == "journal.export")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string path = params.get("path", "").asString();
			std::string error;
			if (!ValidateRelativePath(path, error) || fs::path(path).extension() != ".json")
			{
				WriteError(id, "path_not_allowed", error.empty() ? "path must end with .json" : error,
				           "Use a relative .json path under the working directory.");
				return;
			}
			Json::Value doc;
			doc["schema_version"] = 1;
			doc["frame"] = Json::Value::Int64(m_frame);
			doc["world_hash"] = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			Json::Value entries(Json::arrayValue);
			for (const auto& entry : m_journal)
			{
				Json::Value e;
				e["seq"] = Json::Value::UInt64(entry.seq);
				e["method"] = entry.method;
				e["params"] = entry.params;
				e["time"] = entry.timestamp;
				entries.append(e);
			}
			doc["entries"] = entries;
			const fs::path absolute = fs::absolute(path);
			if (absolute.has_parent_path()) fs::create_directories(absolute.parent_path());
			std::ofstream out(absolute);
			Json::StreamWriterBuilder builder;
			builder["indentation"] = "  ";
			out << Json::writeString(builder, doc);
			if (!out)
			{
				WriteError(id, "internal_error", "failed to write " + absolute.string(),
				           "Check the path is writable.");
				return;
			}
			Json::Value result;
			result["path"] = absolute.string();
			result["entries"] = Json::Value::UInt64(entries.size());
			result["world_hash"] = doc["world_hash"];
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "journal.replay")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string path = params.get("path", "").asString();
			std::string error;
			if (!world || !ValidateRelativePath(path, error) || m_replayActive)
			{
				WriteError(id, "invalid_params", error.empty() ? "no world or replay in progress" : error,
				           "Replay requires a loaded world and no active replay.");
				return;
			}
			std::ifstream in(fs::absolute(path));
			if (!in)
			{
				WriteError(id, "invalid_params", "cannot read " + path,
				           "Export a journal first with journal.export.");
				return;
			}
			Json::Value doc;
			Json::CharReaderBuilder builder;
			std::string errs;
			std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
			std::stringstream buffer;
			buffer << in.rdbuf();
			const std::string text = buffer.str();
			if (!reader->parse(text.data(), text.data() + text.size(), &doc, &errs))
			{
				WriteError(id, "invalid_params", "invalid journal JSON: " + errs,
				           "Use a file produced by journal.export.");
				return;
			}
			m_replayDoc = doc;
			m_replayIndex = 0;
			m_replayApplied = 0;
			m_replaySkipped = 0;
			m_replayId = id;
			m_replayParams = params;
			m_replayKey = params.get("idempotency_key", "").asString();
			m_replayActive = true;
			ProcessReplay();
			return; // replied when replay completes (steps are scheduled normally)
		}

		if (method == "journal.query")
		{
			WriteResponse(id, JournalQuery(request.get("params", Json::Value(Json::objectValue))));
			AfterCompleted();
			return;
		}

		if (method == "log.query")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::uint64_t since = params.get("since", 0).asUInt64();
			const std::uint64_t limit = std::min<std::uint64_t>(params.get("limit", 100).asUInt64(), 500);
			const std::string contains = params.get("contains", "").asString();

			std::ifstream log("eng_log.txt", std::ios::binary);
			if (!log)
			{
				WriteError(id, "log_unavailable", "eng_log.txt not found",
				           "Logs are written next to the executable working directory.");
				return;
			}
			log.seekg(0, std::ios::end);
			const std::uint64_t size = static_cast<std::uint64_t>(log.tellg());
			if (since > size)
			{
				WriteError(id, "invalid_params", "since is past the end of the log",
				           "Use the next_cursor returned by the previous query.");
				return;
			}
			log.seekg(static_cast<std::streamoff>(since));

			Json::Value lines(Json::arrayValue);
			std::string line;
			std::uint64_t cursor = since;
			while (lines.size() < limit && std::getline(log, line))
			{
				cursor = static_cast<std::uint64_t>(log.tellg());
				if (!contains.empty() && line.find(contains) == std::string::npos) continue;
				lines.append(line);
			}
			Json::Value result;
			result["lines"] = lines;
			result["next_cursor"] = Json::Value::UInt64(cursor);
			result["log_size"] = Json::Value::UInt64(size);
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "frame.seed")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			m_frameSeed = params.get("seed", 0).asUInt64();
			m_frameSeedActive = true;
			RngService::Seed("fx", static_cast<std::uint32_t>(m_frameSeed + static_cast<std::uint64_t>(m_frame)));
			Json::Value result;
			result["seed"] = Json::Value::UInt64(m_frameSeed);
			result["active"] = true;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "rng.seed")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string stream = params.get("stream", "world").asString();
			const auto seed = params.get("seed", 0).asUInt();
			RngService::Seed(stream, seed);
			Json::Value result;
			result["stream"] = stream;
			result["seed"] = Json::Value::UInt(seed);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "rng.draw")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string stream = params.get("stream", "world").asString();
			const std::uint64_t count = std::min<std::uint64_t>(params.get("count", 1).asUInt64(), 1024);
			Json::Value values(Json::arrayValue);
			for (std::uint64_t i = 0; i < count; ++i) values.append(RngService::Float(stream));
			Json::Value result;
			result["stream"] = stream;
			result["values"] = values;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "camera.set")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			if (!world || !params["position"].isArray() || !params["target"].isArray())
			{
				WriteError(id, "invalid_params", "position and target arrays are required",
				           "Send {\"position\":[x,y,z],\"target\":[x,y,z]}.");
				return;
			}
			Entity found;
			if (params.isMember("entity"))
			{
				found = world->GetEntityFromID(params["entity"].asUInt());
			}
			else
			{
				const std::string name = params.get("name", "").asString();
				for (const auto& e : world->CanonicalEntityView())
				{
					auto cam = world->GetComponent<PerspectiveCameraCom>(e);
					if (!cam.Valid()) continue;
					if (!name.empty())
					{
						auto idName = world->GetComponent<IDNameCom>(e);
						if (!idName.Valid() || idName->GetName() != name) continue;
					}
					found = e;
					break;
				}
			}
			if (!found.Valid() || !world->HasEntity(found))
			{
				WriteError(id, "unknown_entity", "camera entity not found",
				           "Use scene.snapshot to find an entity with PerspectiveCameraCom.");
				return;
			}
			auto cam = world->GetComponent<PerspectiveCameraCom>(found);
			if (!cam.Valid())
			{
				WriteError(id, "invalid_patch", "entity has no PerspectiveCameraCom",
				           "Pick a camera entity from scene.snapshot.");
				return;
			}
			const auto pos = Vec3f(params["position"][0].asFloat(), params["position"][1].asFloat(),
			                       params["position"][2].asFloat());
			const auto target = Vec3f(params["target"][0].asFloat(), params["target"][1].asFloat(),
			                          params["target"][2].asFloat());
			cam->GetCamera()->SetWorldPosition(pos);
			cam->GetCamera()->SetLookAt(pos, target);
			// The editor camera controller syncs from Transform3DCom each frame;
			// move the transform too so the change survives the next update.
			if (auto transform = world->GetComponent<Transform3DCom>(found); transform.Valid())
			{
				transform->SetGlobalPos(pos);
			}

			Json::Value result;
			result["entity"] = Json::Value::UInt(found.m_id);
			Json::Value pj(Json::arrayValue); pj.append(pos.x); pj.append(pos.y); pj.append(pos.z);
			Json::Value tj(Json::arrayValue); tj.append(target.x); tj.append(target.y); tj.append(target.z);
			result["position"] = pj;
			result["target"] = tj;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "engine.systems")
		{
			GameWorld* world = GameWorld::GetCurrent();
			Json::Value systems(Json::arrayValue);
			if (world)
			{
				for (const auto& name : world->GetAllComponentSystemName()) systems.append(name);
			}
			Json::Value result;
			result["systems"] = systems;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "metrics.snapshot")
		{
			const double dt = FramerateController::GetInstance()->GetFrameTime();
			Json::Value result;
			result["fps"] = dt > 0.0 ? 1.0 / dt : 0.0;
			result["frame_ms"] = dt * 1000.0;
			result["frame"] = Json::Value::Int64(m_frame);
			result["entities"] = Json::Value::UInt64(
				GameWorld::GetCurrent() ? GameWorld::GetCurrent()->CanonicalEntityView().size() : 0);
			result["allocated_bytes"] = Json::Value::UInt64(MemoryManager::GetCurrentManagedMemory());
			result["peak_allocated_bytes"] = Json::Value::UInt64(MemoryManager::GetPeakManagedMemory());
			Json::Value pools(Json::arrayValue);
			for (const auto& pool : MemoryManager::GetPoolStats())
			{
				Json::Value p;
				p["block_size"] = Json::Value::UInt64(pool.blockSize);
				p["allocations"] = Json::Value::UInt64(pool.allocations);
				p["frees"] = Json::Value::UInt64(pool.frees);
				p["live"] = Json::Value::UInt64(pool.live);
				p["peak_live"] = Json::Value::UInt64(pool.peakLive);
				p["fragmentation_ratio"] = pool.peakLive > 0
					? static_cast<double>(pool.peakLive - std::min(pool.peakLive, pool.live)) / pool.peakLive : 0.0;
				pools.append(p);
			}
			result["pools"] = pools;
			std::uint64_t totalAllocs = 0, totalLive = 0;
			for (const auto& pool : MemoryManager::GetPoolStats())
			{
				totalAllocs += pool.allocations;
				totalLive += pool.live;
			}
			result["pool_allocations_total"] = Json::Value::UInt64(totalAllocs);
			result["pool_live_total"] = Json::Value::UInt64(totalLive);
			result["world_updates"] = Json::Value::UInt64(
				GameWorld::GetCurrent() ? GameWorld::GetCurrent()->GetUpdateCount() : 0);
			result["draw_calls"] = Json::Value::UInt64(RendererAPI::s_drawCalls.load());
			result["instance_draws"] = Json::Value::UInt64(RendererAPI::s_instanceDraws.load());
			result["gpu_frame_ms"] = m_gpuTimerReady ? m_lastGpuMs : 0.0;
			result["gpu_timer_ready"] = m_gpuTimerReady;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "engine.capabilities")
		{
			Json::Value result;
			result["protocol_version"] = kProtocolVersion;
			result["schema_version"] = kSchemaVersion;
			result["engine"] = "Engine2021";
			result["build"]["configuration"] =
#if defined(NDEBUG)
				"Release";
#else
				"Debug";
#endif
			result["build"]["compiler"] =
#if defined(_MSC_VER)
				"MSVC";
#elif defined(__clang__)
				"Clang";
#elif defined(__GNUC__)
				"GCC";
#else
				"unknown";
#endif
			result["build"]["platform"] =
#if defined(_WIN32)
				"windows";
#elif defined(__linux__)
				"linux";
#else
				"unknown";
#endif
			result["backends"]["opengl"] = true;
			result["backends"]["vulkan"] = true;
			result["deterministic_scheduling"] = Engine::GetDeterministicScheduling();
			result["hash"]["algorithm"] = "fnv1a64-ecs-v1";
			result["gaps"].append("audio: silent stub on Linux");
			result["gaps"].append("file-watcher: disabled on Linux");
			result["gaps"].append("remotery: disabled on Linux");
			result["gaps"].append("vulkan: compiles, not runtime-verified");
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "scene.validate")
		{
			GameWorld* world = GameWorld::GetCurrent();
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world is loaded yet",
				           "Wait for asset loading to finish, then retry scene.validate.");
				return;
			}
			Json::Value issues(Json::arrayValue);
			std::set<std::string> names;
			std::size_t checked = 0;
			const auto entities = world->CanonicalEntityView();
			for (const auto& e : entities)
			{
				++checked;
				auto addIssue = [&](const char* check, const std::string& message)
				{
					if (issues.size() >= 50) return;
					Json::Value v;
					v["entity"] = Json::Value::UInt(e.m_id);
					v["check"] = check;
					v["message"] = message;
					issues.append(v);
				};
				if (auto t = world->GetComponent<Transform3DCom>(e); t.Valid())
				{
					const auto p3 = t->GetGlobalPos();
					const auto s3 = t->GetGlobalScale();
					for (float v : {p3.x, p3.y, p3.z})
					{
						if (!std::isfinite(v)) { addIssue("transform_finite", "position has NaN/Inf"); break; }
					}
					for (float v : {s3.x, s3.y, s3.z})
					{
						if (!std::isfinite(v)) { addIssue("transform_finite", "scale has NaN/Inf"); break; }
					}
					if (s3.x == 0.0f || s3.y == 0.0f || s3.z == 0.0f)
					{
						addIssue("scale_nonzero", "scale component is zero");
					}
				}
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid())
				{
					const std::string name = n->GetName();
					if (name.empty())
					{
						addIssue("name_nonempty", "IDNameCom name is empty");
					}
					else if (!names.insert(name).second)
					{
						addIssue("name_unique", "duplicate name '" + name + "'");
					}
				}
			}
			Json::Value result;
			result["ok"] = issues.empty();
			result["checked"] = Json::Value::UInt64(checked);
			result["issues"] = issues;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "scene.save")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string path = params.get("path", "").asString();
			std::string error;
			if (!world || !ValidateRelativePath(path, error) || fs::path(path).extension() != ".json")
			{
				WriteError(id, "invalid_params", error.empty() ? "no world or path must end with .json" : error,
				           "Send a relative .json path with a loaded world.");
				return;
			}
			const auto skipType = [](EntityType t)
			{
				return t == static_cast<EntityType>(EngineEntityType::SCENE_ROOT)
				    || t == static_cast<EntityType>(EngineEntityType::EDITOR_CAMERA)
				    || t == static_cast<EntityType>(EngineEntityType::PLAYER_CAMERA)
				    || t == static_cast<EntityType>(15); // demo PLAYER singleton
			};
			Json::Value doc;
			doc["schema_version"] = 1;
			doc["world_hash"] = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			Json::Value entities(Json::arrayValue);
			for (const auto& e : world->CanonicalEntityView())
			{
				if (skipType(e.m_type)) continue;
				Json::Value v;
				v["type"] = Json::Value::UInt(e.m_type);
				if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) v["name"] = n->GetName();
				bool is3d = false;
				if (auto scene = world->GetComponent<Scene3DCom>(e); scene.Valid())
				{
					is3d = true;
					auto data = scene->GetSceneData(false);
					if (data && !data->Name().empty() && data->Name() != "None") v["prefab"] = data->Name();
				}
				v["kind"] = is3d ? "3d" : "empty";
				if (auto t = world->GetComponent<Transform3DCom>(e); t.Valid())
				{
					const auto pos = t->GetGlobalPos();
					const auto scale = t->GetGlobalScale();
					Json::Value pj(Json::arrayValue); pj.append(pos.x); pj.append(pos.y); pj.append(pos.z);
					Json::Value sj(Json::arrayValue); sj.append(scale.x); sj.append(scale.y); sj.append(scale.z);
					v["position"] = pj;
					v["scale"] = sj;
				}
				entities.append(v);
			}
			doc["entities"] = entities;
			const fs::path absolute = fs::absolute(path);
			if (absolute.has_parent_path()) fs::create_directories(absolute.parent_path());
			std::ofstream out(absolute);
			Json::StreamWriterBuilder writer;
			writer["indentation"] = "  ";
			out << Json::writeString(writer, doc);
			Json::Value result;
			result["path"] = absolute.string();
			result["entities"] = Json::Value::UInt64(entities.size());
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "scene.load")
		{
			if (!m_grantedDestructive)
			{
				WriteError(id, "permission_denied", "scene.load is destructive",
				           "Call session.grant {tier:\"destructive\"} first.");
				return;
			}
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string path = params.get("path", "").asString();
			std::string error;
			if (!world || !ValidateRelativePath(path, error))
			{
				WriteError(id, "invalid_params", error.empty() ? "no world" : error,
				           "Send a relative .json path with a loaded world.");
				return;
			}
			std::ifstream in(fs::absolute(path));
			if (!in)
			{
				WriteError(id, "invalid_params", "cannot read " + path,
				           "Save a scene first with scene.save.");
				return;
			}
			std::stringstream buffer;
			buffer << in.rdbuf();
			const std::string text = buffer.str();
			Json::Value doc;
			Json::CharReaderBuilder builder;
			std::string errs;
			std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
			if (!reader->parse(text.data(), text.data() + text.size(), &doc, &errs))
			{
				WriteError(id, "invalid_params", "invalid scene JSON: " + errs,
				           "Use a file produced by scene.save.");
				return;
			}
			const auto skipType = [](EntityType t)
			{
				return t == static_cast<EntityType>(EngineEntityType::SCENE_ROOT)
				    || t == static_cast<EntityType>(EngineEntityType::EDITOR_CAMERA)
				    || t == static_cast<EntityType>(EngineEntityType::PLAYER_CAMERA)
				    || t == static_cast<EntityType>(15);
			};
			std::size_t deleted = 0;
			auto existing = world->CanonicalEntityView();
			for (auto it = existing.rbegin(); it != existing.rend(); ++it)
			{
				if (skipType(it->m_type) || !world->HasEntity(*it)) continue;
				if (auto par = world->GetComponent<ParentCom>(*it); par.Valid())
				{
					const Entity parent = par->GetParent();
					if (parent.Valid() && world->HasEntity(parent))
					{
						if (auto pc = world->GetComponent<ChildrenCom>(parent); pc.Valid()) pc->RemoveEntity(*it);
					}
				}
				world->RemoveEntity(*it);
				++deleted;
			}
			// Purge dangling child entries left by deleted or previously orphaned entities.
			for (const auto& e : world->CanonicalEntityView())
			{
				auto children = world->GetComponent<ChildrenCom>(e);
				if (!children.Valid()) continue;
				const auto kids = children->GetChildren();
				for (const auto& child : kids)
				{
					if (!world->HasEntity(child)) children->RemoveEntity(child);
				}
			}
			std::size_t loaded = 0, missing = 0;
			auto resources = ResourceManager<Scene3DNode>::GetInstance();
			for (const auto& e : doc.get("entities", Json::Value(Json::arrayValue)))
			{
				const EntityType type = static_cast<EntityType>(e.get("type", 0).asUInt());
				const std::string kind = e.get("kind", "empty").asString();
				auto decorator = (kind == "3d")
					? world->GenerateEntity3DNoCollision(type, true, true)
					: world->GenerateEntity(type, true, true);
				const Entity entity = decorator.GetEntity();
				if (e.isMember("name"))
				{
					if (auto n = world->GetComponent<IDNameCom>(entity); n.Valid()) n->SetName(e["name"].asString());
				}
				const std::string prefab = e.get("prefab", "").asString();
				if (!prefab.empty() && resources->Has(prefab))
				{
					Scene3DManager::GetInstance()->LoadSceneNodeToEntity(decorator, prefab);
				}
				else if (!prefab.empty())
				{
					++missing;
				}
				if (auto t = world->GetComponent<Transform3DCom>(entity); t.Valid())
				{
					if (e["position"].isArray())
						t->SetGlobalPos(Vec3f(e["position"][0].asFloat(), e["position"][1].asFloat(), e["position"][2].asFloat()));
					if (e["scale"].isArray())
						t->SetGlobalScale(Vec3f(e["scale"][0].asFloat(), e["scale"][1].asFloat(), e["scale"][2].asFloat()));
				}
				++loaded;
			}
			Json::Value result;
			result["loaded"] = Json::Value::UInt64(loaded);
			result["deleted"] = Json::Value::UInt64(deleted);
			result["missing_prefabs"] = Json::Value::UInt64(missing);
			result["hash"] = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "asset.validate")
		{
			GameWorld* world = GameWorld::GetCurrent();
			if (!world)
			{
				WriteError(id, "engine_not_ready", "No world is loaded yet",
				           "Wait for asset loading to finish, then retry asset.validate.");
				return;
			}
			Json::Value issues(Json::arrayValue);
			std::size_t checked = 0;
			for (const auto& e : world->CanonicalEntityView())
			{
				const auto type = static_cast<std::uint32_t>(e.m_type);
				const bool renderableType = type == 2 || type == 4 || type == 5 || type == 16;
				auto scene = world->GetComponent<Scene3DCom>(e);
				if (!scene.Valid() || (!renderableType && !scene->GetSceneData(false))) continue;
				++checked;
				auto data = scene->GetSceneData(false);
				if (!data || data->Name().empty() || data->Name() == "None" || data->empty())
				{
					Json::Value issue;
					issue["entity"] = Json::Value::UInt(e.m_id);
					if (auto n = world->GetComponent<IDNameCom>(e); n.Valid()) issue["name"] = n->GetName();
					issue["issue"] = !data ? "missing_scene_node" : "empty_scene_node";
					if (issues.size() < 100) issues.append(issue);
				}
			}
			Json::Value result;
			result["ok"] = issues.empty();
			result["checked"] = Json::Value::UInt64(checked);
			result["issues"] = issues;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "selection.set" || method == "selection.add")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("name", "").asString();
			const Json::Value entities = params.get("entities", Json::Value(Json::arrayValue));
			if (name.empty() || !entities.isArray() || !world)
			{
				WriteError(id, "invalid_params", "name and entities are required",
				           "Send {\"name\":\"group\",\"entities\":[ids]}.");
				return;
			}
			auto& selection = m_selections[name];
			if (method == "selection.set") selection.clear();
			for (const auto& e : entities)
			{
				const Entity entity = world->GetEntityFromID(e.asUInt());
				if (!entity.Valid() || !world->HasEntity(entity))
				{
					WriteError(id, "unknown_entity", "entity not found",
					           "Use scene.snapshot to list entity ids.");
					return;
				}
				selection.push_back(entity.m_id);
			}
			Json::Value ids(Json::arrayValue);
			for (auto id : selection) ids.append(Json::Value::UInt(id));
			Json::Value result;
			result["name"] = name;
			result["entities"] = ids;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "selection.clear")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string name = params.get("name", "").asString();
			const auto removed = m_selections.erase(name);
			Json::Value result;
			result["name"] = name;
			result["removed"] = removed > 0;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "selection.list")
		{
			Json::Value groups(Json::arrayValue);
			for (const auto& [name, ids] : m_selections)
			{
				Json::Value g;
				g["name"] = name;
				Json::Value arr(Json::arrayValue);
				for (auto id : ids) arr.append(Json::Value::UInt(id));
				g["entities"] = arr;
				groups.append(g);
			}
			Json::Value result;
			result["selections"] = groups;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "proposal.stage")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			LongMarch_Vector<ComponentRegistry::PatchOp> ops;
			std::string error, hint;
			if (!world || !ComponentRegistry::ParseOps(params.get("ops", Json::Value(Json::arrayValue)), ops, error, hint))
			{
				WriteError(id, "invalid_params", error.empty() ? "no world" : error, hint);
				return;
			}
			for (const auto& op : ops)
			{
				if (!ComponentRegistry::Validate(world, op, error, hint))
				{
					WriteError(id, "invalid_patch", error, hint);
					return;
				}
			}
			Proposal proposal;
			proposal.id = m_nextProposal++;
			proposal.name = params.get("name", "").asString();
			proposal.owner = params.get("owner", m_sessionId).asString();
			proposal.ops = ops;
			m_proposals[proposal.id] = proposal;
			Json::Value result;
			result["proposal"] = Json::Value::UInt64(proposal.id);
			result["name"] = proposal.name;
			result["changes"] = ProposalChanges(world, ops);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "proposal.list")
		{
			Json::Value list(Json::arrayValue);
			for (const auto& [id, p] : m_proposals)
			{
				Json::Value v;
				v["proposal"] = Json::Value::UInt64(id);
				v["name"] = p.name;
				v["owner"] = p.owner;
				v["ops"] = Json::Value::UInt64(p.ops.size());
				list.append(v);
			}
			Json::Value result;
			result["proposals"] = list;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "proposal.show" || method == "proposal.apply" || method == "proposal.drop")
		{
			GameWorld* world = GameWorld::GetCurrent();
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::uint64_t pid = params.get("proposal", 0).asUInt64();
			auto it = m_proposals.find(pid);
			if (it == m_proposals.end())
			{
				WriteError(id, "proposal_not_found", "unknown proposal id",
				           "Use proposal.list to see staged proposals.");
				return;
			}
			if (method == "proposal.drop")
			{
				m_proposals.erase(it);
				Json::Value result;
				result["dropped"] = Json::Value::UInt64(pid);
				WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
				AfterCompleted();
				return;
			}
			if (method == "proposal.show")
			{
				Json::Value result;
				result["proposal"] = Json::Value::UInt64(pid);
				result["name"] = it->second.name;
				result["owner"] = it->second.owner;
				result["changes"] = ProposalChanges(world, it->second.ops);
				WriteResponse(id, result);
				AfterCompleted();
				return;
			}
			// apply
			const std::string owner = it->second.owner;
			std::string error, hint;
			for (const auto& op : it->second.ops)
			{
				if (auto lease = m_leases.find(op.entityId); lease != m_leases.end() && lease->second != owner)
				{
					WriteError(id, "lease_conflict", "entity " + std::to_string(op.entityId)
					           + " is leased by '" + lease->second + "'",
					           "Release the lease or use the owning owner name.");
					return;
				}
				if (!ComponentRegistry::Validate(world, op, error, hint))
				{
					WriteError(id, "invalid_patch", error, hint);
					return;
				}
			}
			const Json::Value changes = ProposalChanges(world, it->second.ops);
			for (const auto& op : it->second.ops) ComponentRegistry::Apply(world, op);
			Json::Value result;
			result["applied"] = Json::Value::UInt64(it->second.ops.size());
			result["proposal"] = Json::Value::UInt64(pid);
			result["changes"] = changes;
			result["hash"] = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			m_proposals.erase(it);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "lease.acquire" || method == "lease.release")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string owner = params.get("owner", m_sessionId).asString();
			const Json::Value entities = params.get("entities", Json::Value(Json::arrayValue));
			GameWorld* world = GameWorld::GetCurrent();
			if (!world || !entities.isArray())
			{
				WriteError(id, "invalid_params", "entities array and a loaded world are required",
				           "Send {\"entities\":[ids],\"owner\":\"name\"}.");
				return;
			}
			Json::Value granted(Json::arrayValue);
			for (const auto& e : entities)
			{
				const Entity entity = world->GetEntityFromID(e.asUInt());
				if (!entity.Valid() || !world->HasEntity(entity))
				{
					WriteError(id, "unknown_entity", "entity not found",
					           "Use scene.snapshot to list entity ids.");
					return;
				}
				if (method == "lease.acquire")
				{
					if (auto it = m_leases.find(entity.m_id);
					    it != m_leases.end() && it->second != owner)
					{
						WriteError(id, "lease_conflict", "entity is leased by '" + it->second + "'",
						           "Release the lease or use the owning session.");
						return;
					}
					m_leases[entity.m_id] = owner;
				}
				else
				{
					if (auto it = m_leases.find(entity.m_id);
					    it != m_leases.end() && it->second == owner)
					{
						m_leases.erase(it);
					}
				}
				granted.append(Json::Value::UInt(entity.m_id));
			}
			Json::Value result;
			result["entities"] = granted;
			result["owner"] = owner;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "lease.list")
		{
			Json::Value leases(Json::arrayValue);
			for (const auto& [id, owner] : m_leases)
			{
				Json::Value l;
				l["entity"] = Json::Value::UInt(id);
				l["owner"] = owner;
				leases.append(l);
			}
			Json::Value result;
			result["leases"] = leases;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "config.get")
		{
			auto rate = FramerateController::GetInstance();
			Json::Value result;
			result["target_frame_ms"] = rate->GetTargetFrameTime() * 1000.0;
			result["high_precision"] = rate->GetHighPrecisionMode();
			result["max_framerate"] = rate->GetTargetFrameTime() > 0.0
				? Json::Value::UInt(static_cast<unsigned>(1.0 / rate->GetTargetFrameTime())) : Json::Value::UInt(0);
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "config.set")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string key = params.get("key", "").asString();
			auto rate = FramerateController::GetInstance();
			Json::Value result;
			result["key"] = key;
			if (key == "max_framerate")
			{
				const int value = params.get("value", 0).asInt();
				if (value < 15 || value > 1000)
				{
					WriteError(id, "invalid_params", "max_framerate must be in [15, 1000]",
					           "Send an integer between 15 and 1000.");
					return;
				}
				rate->SetMaxFrameRate(static_cast<unsigned>(value));
				result["value"] = value;
			}
			else if (key == "high_precision")
			{
				if (!params["value"].isBool())
				{
					WriteError(id, "invalid_params", "high_precision expects a boolean",
					           "Send true or false.");
					return;
				}
				rate->SetHighPrecisionMode(params["value"].asBool());
				result["value"] = params["value"];
			}
			else
			{
				WriteError(id, "invalid_params", "unknown config key '" + key + "'",
				           "Allowed keys: max_framerate, high_precision.");
				return;
			}
			result["target_frame_ms"] = rate->GetTargetFrameTime() * 1000.0;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "limits.set")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			m_maxEntities = params.get("max_entities", 0).asUInt64();
			Json::Value result;
			result["max_entities"] = Json::Value::UInt64(m_maxEntities);
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "limits.get")
		{
			Json::Value result;
			result["max_entities"] = Json::Value::UInt64(m_maxEntities);
			result["entities"] = Json::Value::UInt64(
				GameWorld::GetCurrent() ? GameWorld::GetCurrent()->CanonicalEntityView().size() : 0);
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "watchdog.configure")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			m_watchdogEnabled = params.get("enabled", true).asBool();
			m_maxFrameMs = params.get("max_frame_ms", m_maxFrameMs).asDouble();
			Json::Value result;
			result["enabled"] = m_watchdogEnabled;
			result["max_frame_ms"] = m_maxFrameMs;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "jobs.submit")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string tool = params.get("tool", "").asString();
			const Json::Value toolParams = params.get("params", Json::Value(Json::objectValue));
			const std::string path = toolParams.get("path", toolParams.get("dir", "")).asString();
			std::string error;
			if ((tool != "asset.hash" && tool != "asset.list") || !ValidateRelativePath(path, error))
			{
				WriteError(id, "invalid_params", "unsupported job or path",
				           "Use tool asset.hash {path} or asset.list {dir} with relative paths.");
				return;
			}
			auto job = std::make_shared<AsyncJob>();
			job->id = m_nextJob++;
			job->tool = tool;
			{
				std::lock_guard<std::mutex> lock(m_jobsMutex);
				m_jobs[job->id] = job;
			}
			const bool recursive = toolParams.get("recursive", false).asBool();
			const std::uint64_t limit = std::min<std::uint64_t>(toolParams.get("limit", 500).asUInt64(), 500);
			std::thread([job, tool, path, recursive, limit]()
			{
				try
				{
					const fs::path absolute = fs::absolute(path);
					if (tool == "asset.hash")
					{
						if (!fs::exists(absolute) || !fs::is_regular_file(absolute))
						{
							job->state = "failed";
							job->error = "file not found: " + path;
							return;
						}
						job->result["path"] = absolute.string();
						job->result["size"] = Json::Value::UInt64(fs::file_size(absolute));
						job->result["hash"] = FnvHashFile(absolute);
					}
					else
					{
						if (!fs::exists(absolute) || !fs::is_directory(absolute))
						{
							job->state = "failed";
							job->error = "directory not found: " + path;
							return;
						}
						Json::Value files(Json::arrayValue);
						auto add = [&](const fs::directory_entry& e)
						{
							if (job->cancel.load() || files.size() >= limit) return;
							if (!e.is_regular_file()) return;
							Json::Value f;
							f["path"] = e.path().string();
							f["size"] = Json::Value::UInt64(e.file_size());
							files.append(f);
						};
						if (recursive) { for (const auto& e : fs::recursive_directory_iterator(absolute)) add(e); }
						else { for (const auto& e : fs::directory_iterator(absolute)) add(e); }
						job->result["dir"] = absolute.string();
						job->result["files"] = files;
						job->result["cancelled"] = job->cancel.load();
					}
					job->state = job->cancel.load() ? "cancelled" : "done";
				}
				catch (const std::exception& e)
				{
					job->state = "failed";
					job->error = e.what();
				}
			}).detach();

			Json::Value result;
			result["job"] = Json::Value::UInt64(job->id);
			result["state"] = job->state;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "jobs.status" || method == "jobs.wait")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::uint64_t jobId = params.get("job", 0).asUInt64();
			std::shared_ptr<AsyncJob> job;
			{
				std::lock_guard<std::mutex> lock(m_jobsMutex);
				if (auto it = m_jobs.find(jobId); it != m_jobs.end()) job = it->second;
			}
			if (!job)
			{
				WriteError(id, "job_not_found", "unknown job id",
				           "Use jobs.submit and keep the returned id.");
				return;
			}
			if (method == "jobs.wait")
			{
				const std::uint64_t timeout = params.get("timeout_ms", 5000).asUInt64();
				const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);
				while (job->state == "running" && std::chrono::steady_clock::now() < deadline)
				{
					std::this_thread::sleep_for(std::chrono::milliseconds(5));
				}
			}
			Json::Value result;
			result["job"] = Json::Value::UInt64(job->id);
			result["tool"] = job->tool;
			result["state"] = job->state;
			if (job->state == "done" || job->state == "cancelled") result["result"] = job->result;
			if (job->state == "failed") result["error"] = job->error;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "jobs.cancel")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::uint64_t jobId = params.get("job", 0).asUInt64();
			std::shared_ptr<AsyncJob> job;
			{
				std::lock_guard<std::mutex> lock(m_jobsMutex);
				if (auto it = m_jobs.find(jobId); it != m_jobs.end()) job = it->second;
			}
			if (!job)
			{
				WriteError(id, "job_not_found", "unknown job id",
				           "Use jobs.submit and keep the returned id.");
				return;
			}
			job->cancel.store(true);
			Json::Value result;
			result["job"] = Json::Value::UInt64(job->id);
			result["state"] = job->state;
			result["cancel_requested"] = true;
			WriteMutatingResult(id, result, method, params, params.get("idempotency_key", "").asString());
			AfterCompleted();
			return;
		}

		if (method == "asset.stat")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string path = params.get("path", "").asString();
			std::string error;
			if (!ValidateRelativePath(path, error))
			{
				WriteError(id, "path_not_allowed", error,
				           "Use a path relative to the working directory without '..'.");
				return;
			}
			const fs::path absolute = fs::absolute(path);
			const bool exists = fs::exists(absolute) && fs::is_regular_file(absolute);
			Json::Value result;
			result["path"] = absolute.string();
			result["exists"] = exists;
			if (exists)
			{
				result["size"] = Json::Value::UInt64(fs::file_size(absolute));
				result["extension"] = absolute.extension().string();
				result["hash"] = FnvHashFile(absolute);
			}
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "asset.list")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string dir = params.get("dir", "").asString();
			const bool recursive = params.get("recursive", false).asBool();
			const std::uint64_t limit = std::min<std::uint64_t>(params.get("limit", 200).asUInt64(), 500);
			std::string error;
			if (!ValidateRelativePath(dir, error))
			{
				WriteError(id, "path_not_allowed", error,
				           "Use a directory relative to the working directory.");
				return;
			}
			const fs::path root = fs::absolute(dir);
			if (!fs::exists(root) || !fs::is_directory(root))
			{
				WriteError(id, "invalid_params", "directory not found: " + dir,
				           "Check the path under the working directory.");
				return;
			}
			Json::Value files(Json::arrayValue);
			auto add = [&](const fs::directory_entry& e)
			{
				if (files.size() >= limit) return;
				if (!e.is_regular_file()) return;
				Json::Value f;
				f["path"] = fs::relative(e.path(), fs::current_path()).string();
				f["size"] = Json::Value::UInt64(e.file_size());
				files.append(f);
			};
			if (recursive)
			{
				for (const auto& e : fs::recursive_directory_iterator(root)) add(e);
			}
			else
			{
				for (const auto& e : fs::directory_iterator(root)) add(e);
			}
			Json::Value result;
			result["dir"] = root.string();
			result["files"] = files;
			result["truncated"] = files.size() >= limit;
			WriteResponse(id, result);
			AfterCompleted();
			return;
		}

		if (method == "errors.list")
		{
			WriteResponse(id, ErrorCatalog::All());
			AfterCompleted();
			return;
		}

		if (method == "engine.status")
		{
			Json::Value result;
			result["paused"] = Engine::GetPaused();
			result["frame"] = Json::Value::Int64(m_frame);
			result["sim_time"] = m_simTime;
			result["engine_mode"] = static_cast<int>(Engine::GetEngineMode());
			result["watchdog_count"] = Json::Value::UInt64(m_watchdogCount);
			result["last_watchdog_ms"] = m_lastWatchdogMs;
			result["max_entities"] = Json::Value::UInt64(m_maxEntities);
			WriteResponse(id, result);
			return;
		}

		if (method == "time.pause" || method == "time.resume")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string key = params.get("idempotency_key", "").asString();
			if (!key.empty())
			{
				if (auto it = m_idempotent.find(key); it != m_idempotent.end())
				{
					Json::Value cached = it->second;
					if (cached.isObject()) cached["replayed"] = true;
					else
					{
						Json::Value wrapped;
						wrapped["replayed"] = true;
						wrapped["result"] = cached;
						cached = wrapped;
					}
					WriteResponse(id, cached);
					return;
				}
			}
			if (method == "time.pause") Engine::SetPaused(true);
			else
			{
				Engine::SetFrameTimeOverride(0.0);
				Engine::SetPaused(false);
			}
			WriteMutatingResult(id, Json::Value(true), method, params, key);
			AfterCompleted();
			return;
		}

		if (method == "time.step")
		{
			Json::Value params = request.get("params", Json::Value(Json::objectValue));
			const std::string key = params.get("idempotency_key", "").asString();
			if (!key.empty())
			{
				if (auto it = m_idempotent.find(key); it != m_idempotent.end())
				{
					Json::Value cached = it->second;
					if (cached.isObject()) cached["replayed"] = true;
					else
					{
						Json::Value wrapped;
						wrapped["replayed"] = true;
						wrapped["result"] = cached;
						cached = wrapped;
					}
					WriteResponse(id, cached);
					return;
				}
			}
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
			m_stepParams = params;
			m_pendingStepKey = key;
			FramerateController::GetInstance()->SetFrameLimiterEnabled(false);
			Window::SetSkipPresent(true);
			Engine::SetFrameTimeOverride(m_stepDt);
			Engine::SetPaused(false);
			return; // replied from OnFrameEnd
		}

		if (method == "engine.quit")
		{
			const Json::Value params = request.get("params", Json::Value(Json::objectValue));
			WriteMutatingResult(id, Json::Value(true), method, params, "");
			// Agent sessions exit without engine teardown: destructors can race
			// async asset work and crash after the client already has its reply.
			ExitNow();
		}

		WriteError(id, "not_implemented", "Method is not implemented yet: " + method,
		           "Call tools.list to see the implemented surface.");
	}

	void AgentServer::ProcessReplay()
	{
		GameWorld* world = GameWorld::GetCurrent();
		if (!world)
		{
			m_replayActive = false;
			return;
		}
		const Json::Value entries = m_replayDoc.get("entries", Json::Value(Json::arrayValue));
		while (m_replayActive && m_replayIndex < entries.size())
		{
			const Json::Value entry = entries[static_cast<Json::ArrayIndex>(m_replayIndex++)];
			const std::string method = entry.get("method", "").asString();
			const Json::Value params = entry.get("params", Json::Value(Json::objectValue));
			if (method == "scene.patch")
			{
				LongMarch_Vector<ComponentRegistry::PatchOp> ops;
				std::string verr, vhint;
				if (!ComponentRegistry::ParseOps(params.get("ops", Json::Value(Json::arrayValue)), ops, verr, vhint))
				{
					m_replayActive = false;
					WriteError(m_replayId, "invalid_patch", verr, vhint);
					return;
				}
				for (const auto& op : ops)
				{
					if (!ComponentRegistry::Validate(world, op, verr, vhint))
					{
						m_replayActive = false;
						WriteError(m_replayId, "invalid_patch", verr, vhint);
						return;
					}
				}
				for (const auto& op : ops) ComponentRegistry::Apply(world, op);
				++m_replayApplied;
			}
			else if (method == "input.key")
			{
				const int key = params.get("key", -1).asInt();
				const std::string action = params.get("action", "tap").asString();
				if (key < 0)
				{
					++m_replaySkipped;
					continue;
				}
				auto input = InputManager::GetInstance();
				if (action == "release") input->UpdateKeyboardState(key, false, false);
				else
				{
					input->UpdateKeyboardState(key, true, false);
					input->InjectKeyTrigger(key);
					if (action == "tap") input->UpdateKeyboardState(key, false, false);
				}
				++m_replayApplied;
			}
			else if (method == "time.step")
			{
				const long long frames = params.get("frames", 0).asInt64();
				const double dt = params.get("dt", 1.0 / 60.0).asDouble();
				if (frames <= 0) { ++m_replaySkipped; continue; }
				m_stepDt = dt;
				m_stepFrames = frames;
				m_stepRemaining = frames;
				m_stepActive = true;
				m_stepId = Json::Value(); // no per-step reply
				m_stepParams = Json::Value();
				m_pendingStepKey.clear();
				FramerateController::GetInstance()->SetFrameLimiterEnabled(false);
				Window::SetSkipPresent(true);
				Engine::SetFrameTimeOverride(dt);
				Engine::SetPaused(false);
				return; // resume in OnFrameEnd
			}
			else
			{
				++m_replaySkipped;
			}
		}
		if (m_replayActive)
		{
			m_replayActive = false;
			Json::Value result;
			result["replayed"] = Json::Value::UInt64(m_replayApplied);
			result["skipped"] = Json::Value::UInt64(m_replaySkipped);
			result["hash"] = WorldHasher::ToHex(WorldHasher::HashCurrentWorld().hash);
			Engine::SetPaused(true);
			WriteMutatingResult(m_replayId, result, "journal.replay", m_replayParams, m_replayKey);
		}
	}

	void AgentServer::DrawOverlayText()
	{
		if (m_overlayTexts.empty()) return;
		if (m_textProgram == 0)
		{
			const char* vs = "#version 450\nlayout(location=0) in vec2 aPos;\n"
			                 "layout(location=1) in vec2 aUV;\nlayout(location=2) in vec3 aColor;\n"
			                 "out vec2 vUV; out vec3 vColor;\n"
			                 "void main(){ vUV=aUV; vColor=aColor; gl_Position=vec4(aPos,0.0,1.0); }\n";
			const char* fs = "#version 450\nin vec2 vUV; in vec3 vColor;\n"
			                 "uniform sampler2D uTex; out vec4 FragColor;\n"
			                 "void main(){ float a=texture(uTex,vUV).a; FragColor=vec4(vColor,a); }\n";
			auto compile = [](GLenum type, const char* src)
			{
				GLuint s = glCreateShader(type);
				glShaderSource(s, 1, &src, nullptr);
				glCompileShader(s);
				return s;
			};
			GLuint v = compile(GL_VERTEX_SHADER, vs);
			GLuint f = compile(GL_FRAGMENT_SHADER, fs);
			m_textProgram = glCreateProgram();
			glAttachShader(m_textProgram, v);
			glAttachShader(m_textProgram, f);
			glLinkProgram(m_textProgram);
			glDeleteShader(v);
			glDeleteShader(f);
			glGenVertexArrays(1, &m_textVao);
			glGenBuffers(1, &m_textVbo);

			ImFontAtlas* atlas = ImGui::GetIO().Fonts;
			if (atlas)
			{
				unsigned char* pixels = nullptr;
				int w = 0, h = 0;
				atlas->GetTexDataAsRGBA32(&pixels, &w, &h);
				glGenTextures(1, &m_textTexture);
				glBindTexture(GL_TEXTURE_2D, m_textTexture);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
				glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
			}
		}
		ImFont* font = ImGui::GetFont();
		if (!font || m_textTexture == 0) return;
		const int w = Engine::GetWindow() ? static_cast<int>(Engine::GetWindow()->GetWidth()) : 1920;
		const int h = Engine::GetWindow() ? static_cast<int>(Engine::GetWindow()->GetHeight()) : 1080;
		std::vector<float> data;
		for (const auto& item : m_overlayTexts)
		{
			float cursor = 0.0f;
			for (char ch : item.text)
			{
				const ImFontGlyph* g = font->FindGlyph(static_cast<ImWchar>(static_cast<unsigned char>(ch)));
				if (!g) continue;
				const float x0 = item.x + cursor + g->X0 * item.scale;
				const float y0 = item.y + g->Y0 * item.scale;
				const float x1 = item.x + cursor + g->X1 * item.scale;
				const float y1 = item.y + g->Y1 * item.scale;
				const float ndc[4] = { x0 / w * 2.0f - 1.0f, 1.0f - y0 / h * 2.0f,
				                       x1 / w * 2.0f - 1.0f, 1.0f - y1 / h * 2.0f };
				const float r = item.r / 255.0f, gg = item.g / 255.0f, b = item.b / 255.0f;
				const float verts[6][7] = {
					{ndc[0], ndc[1], g->U0, g->V0, r, gg, b},
					{ndc[2], ndc[1], g->U1, g->V0, r, gg, b},
					{ndc[2], ndc[3], g->U1, g->V1, r, gg, b},
					{ndc[0], ndc[1], g->U0, g->V0, r, gg, b},
					{ndc[2], ndc[3], g->U1, g->V1, r, gg, b},
					{ndc[0], ndc[3], g->U0, g->V1, r, gg, b},
				};
				for (const auto& vtx : verts) for (float value : vtx) data.push_back(value);
				cursor += g->AdvanceX * item.scale;
			}
		}
		if (data.empty()) return;
		glUseProgram(m_textProgram);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, m_textTexture);
		glUniform1i(glGetUniformLocation(m_textProgram, "uTex"), 0);
		glBindVertexArray(m_textVao);
		glBindBuffer(GL_ARRAY_BUFFER, m_textVbo);
		glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STREAM_DRAW);
		const GLsizei stride = 7 * sizeof(float);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(float)));
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDisable(GL_DEPTH_TEST);
		GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
		glDisable(GL_CULL_FACE);
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(data.size() / 7));
		if (cullWasEnabled) glEnable(GL_CULL_FACE);
		glEnable(GL_DEPTH_TEST);
		glDisable(GL_BLEND);
		glBindVertexArray(0);
		glUseProgram(0);
	}

	void AgentServer::DrawDebugLines()
	{
		if (m_debugFrames <= 0 || m_debugLines.empty()) return;
		if (m_debugProgram == 0)
		{
			const char* vs = "#version 450\nlayout(location=0) in vec2 aPos;\n"
			                 "layout(location=1) in vec3 aColor;\nout vec3 vColor;\n"
			                 "void main(){ vColor=aColor; gl_Position=vec4(aPos,0.0,1.0); }\n";
			const char* fs = "#version 450\nin vec3 vColor;\nout vec4 FragColor;\n"
			                 "void main(){ float a=texture(uTex,vUV).a; FragColor=vec4(vColor,a); }\n";
			auto compile = [](GLenum type, const char* src)
			{
				GLuint s = glCreateShader(type);
				glShaderSource(s, 1, &src, nullptr);
				glCompileShader(s);
				return s;
			};
			GLuint v = compile(GL_VERTEX_SHADER, vs);
			GLuint f = compile(GL_FRAGMENT_SHADER, fs);
			m_debugProgram = glCreateProgram();
			glAttachShader(m_debugProgram, v);
			glAttachShader(m_debugProgram, f);
			glLinkProgram(m_debugProgram);
			glDeleteShader(v);
			glDeleteShader(f);
			glGenVertexArrays(1, &m_debugVao);
			glGenBuffers(1, &m_debugVbo);
		}
		const int w = Engine::GetWindow() ? static_cast<int>(Engine::GetWindow()->GetWidth()) : 1920;
		const int h = Engine::GetWindow() ? static_cast<int>(Engine::GetWindow()->GetHeight()) : 1080;
		std::vector<float> data;
		data.reserve(m_debugLines.size() * 10);
		for (const auto& l : m_debugLines)
		{
			const float xs[2] = { l.x0, l.x1 };
			const float ys[2] = { l.y0, l.y1 };
			for (int i = 0; i < 2; ++i)
			{
				data.push_back(xs[i] / w * 2.0f - 1.0f);
				data.push_back(1.0f - ys[i] / h * 2.0f);
				data.push_back(l.r); data.push_back(l.g); data.push_back(l.b);
			}
		}
		glUseProgram(m_debugProgram);
		glBindVertexArray(m_debugVao);
		glBindBuffer(GL_ARRAY_BUFFER, m_debugVbo);
		glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STREAM_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
		glDisable(GL_DEPTH_TEST);
		glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(m_debugLines.size() * 2));
		glEnable(GL_DEPTH_TEST);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glUseProgram(0);
		while (glGetError() != GL_NO_ERROR) {}
	}

	void AgentServer::OnPreSwap()
	{
		DrawOverlayText();
		DrawDebugLines();
		if (m_gpuQueryActive)
		{
			glEndQuery(GL_TIME_ELAPSED);
			m_gpuQueryActive = false;
			m_gpuQueryEnded = true;
		}
		if (m_readPending)
		{
			std::string error;
			if (!FrameCapture::ReadRegion(m_readX, m_readY, m_readW, m_readH, m_readResult, error))
			{
				m_readResult.width = -1;
				m_readResult.height = 0;
			}
			return;
		}
		if (!m_capturePending || m_captureHasImage) return;
		FrameCapture::Result shot;
		if (FrameCapture::CapturePng(m_capturePath, shot, m_captureError))
		{
			m_captureHasImage = true;
			m_captureWidth = shot.width;
			m_captureHeight = shot.height;
			m_captureNonBlack = shot.nonBlackPixels;
			m_captureAbsPath = shot.absolutePath;
		}
	}

	void AgentServer::OnFrameEnd()
	{
		++m_frame;
		if (m_frameSeedActive)
		{
			RngService::Seed("fx", static_cast<std::uint32_t>(m_frameSeed + static_cast<std::uint64_t>(m_frame)));
		}
		if (m_watchdogEnabled)
		{
			const double frameMs = FramerateController::GetInstance()->GetFrameTime() * 1000.0;
			if (frameMs > m_maxFrameMs)
			{
				++m_watchdogCount;
				m_lastWatchdogMs = frameMs;
				Json::Value params;
				params["frame"] = Json::Value::Int64(m_frame);
				params["frame_ms"] = frameMs;
				params["threshold_ms"] = m_maxFrameMs;
				WriteNotification("engine.watchdog", params);
				AgentEvent ev;
				ev.seq = m_nextEvent++;
				ev.type = "watchdog";
				ev.time = std::chrono::duration<double>(
					std::chrono::system_clock::now().time_since_epoch()).count();
				ev.data = params;
				m_events.push_back(ev);
				while (m_events.size() > 1000) m_events.pop_front();
			}
		}
		if (!m_hookCode.empty())
		{
			lua_State* L = luaL_newstate();
			luaL_requiref(L, "_G", luaopen_base, 1); lua_pop(L, 1);
			luaL_requiref(L, "math", luaopen_math, 1); lua_pop(L, 1);
			luaL_requiref(L, "string", luaopen_string, 1); lua_pop(L, 1);
			luaL_requiref(L, "table", luaopen_table, 1); lua_pop(L, 1);
			g_luaSteps = 20000;
			lua_sethook(L, LuaLimitHook, LUA_MASKCOUNT, 1000);
			bool veto = false;
			bool ok = false;
			if (luaL_loadstring(L, m_hookCode.c_str()) == LUA_OK && lua_pcall(L, 0, 1, 0) == LUA_OK)
			{
				ok = true;
				veto = lua_isboolean(L, -1) && !lua_toboolean(L, -1);
			}
			lua_close(L);
			if (veto) m_vetoOnce = true;
			AgentEvent ev;
			ev.seq = m_nextEvent++;
			ev.type = "hook.frame_end";
			ev.time = std::chrono::duration<double>(
				std::chrono::system_clock::now().time_since_epoch()).count();
			ev.data["ok"] = ok;
			ev.data["veto"] = veto;
			m_events.push_back(ev);
			while (m_events.size() > 1000) m_events.pop_front();
		}
		for (auto it = m_overlayTexts.begin(); it != m_overlayTexts.end();)
		{
			if (--it->frames <= 0) it = m_overlayTexts.erase(it);
			else ++it;
		}
		if (m_debugFrames > 0) --m_debugFrames;
		InputManager::GetInstance()->ClearInjectedTriggers();
		for (int key : m_autoReleaseKeys)
		{
			InputManager::GetInstance()->UpdateKeyboardState(key, false, false);
		}
		if (!m_autoReleaseKeys.empty() && m_autoReleaseRestorePaused)
		{
			Engine::SetPaused(true);
		}
		m_autoReleaseKeys.clear();
		m_autoReleaseRestorePaused = false;

		if (m_readPending)
		{
			m_readPending = false;
			if (m_readResult.width > 0)
			{
				Json::Value result;
				result["width"] = m_readResult.width;
				result["height"] = m_readResult.height;
				Json::Value avg(Json::arrayValue);
				Json::Value center(Json::arrayValue);
				for (int c = 0; c < 4; ++c)
				{
					avg.append(m_readResult.average[c]);
					center.append(m_readResult.center[c]);
				}
				result["average"] = avg;
				result["center"] = center;
				result["frame"] = Json::Value::Int64(m_frame);
				WriteResponse(m_readId, result);
			}
			else
			{
				WriteError(m_readId, "invalid_params", "region outside the framebuffer",
				           "Keep the region inside the window size.");
			}
			m_readId = Json::Value();
			FramerateController::GetInstance()->SetFrameLimiterEnabled(true);
			Window::SetSkipPresent(false);
			if (m_readRestorePaused) Engine::SetPaused(true);
		}

		if (m_capturePending)
		{
			m_capturePending = false;
			if (m_captureHasImage)
			{
				Json::Value result;
				result["path"] = m_captureAbsPath;
				result["width"] = m_captureWidth;
				result["height"] = m_captureHeight;
				result["non_black_pixels"] = Json::Value::UInt64(m_captureNonBlack);
				result["frame"] = Json::Value::Int64(m_frame);
				WriteResponse(m_captureId, result);
				AfterCompleted();
			}
			else
			{
				WriteError(m_captureId, "capture_failed", m_captureError,
				           "Capture runs before the window swap; step once and retry.");
			}
			if (m_thumbnailRestore && GameWorld::GetCurrent())
			{
				auto world = GameWorld::GetCurrent();
				for (const auto& [entity, visible] : m_thumbHidden)
				{
					if (auto s3 = world->GetComponent<Scene3DCom>(entity); s3.Valid()) s3->SetVisiable(visible);
				}
				m_thumbHidden.clear();
				if (m_thumbTarget.Valid() && world->HasEntity(m_thumbTarget))
				{
					if (auto tr = world->GetComponent<Transform3DCom>(m_thumbTarget); tr.Valid())
					{
						tr->SetGlobalPos(m_thumbTargetPos);
					}
				}
				m_thumbnailRestore = false;
			}
			m_captureId = Json::Value();
			m_captureHasImage = false;
			FramerateController::GetInstance()->SetFrameLimiterEnabled(true);
			Window::SetSkipPresent(false);
			if (m_captureRestorePaused) Engine::SetPaused(true);
		}

		if (m_quitPending)
		{
			m_quitPending = false;
			Engine::SetQuit(true);
			return;
		}
		if (!m_stepActive) return;

		m_simTime += m_stepDt;
		if (--m_stepRemaining <= 0)
		{
			m_stepActive = false;
			Engine::SetPaused(true);
			FramerateController::GetInstance()->SetFrameLimiterEnabled(true);
			Window::SetSkipPresent(false);
			InputManager::GetInstance()->ClearInjectedTriggers();
			if (m_replayActive)
			{
				ProcessReplay();
				return;
			}

			Json::Value result;
			if (m_memoryCheck)
			{
				const std::size_t after = MemoryManager::GetCurrentManagedMemory();
				result["frames"] = Json::Value::Int64(m_stepFrames);
				result["before"] = Json::Value::UInt64(m_memoryBefore);
				result["after"] = Json::Value::UInt64(after);
				result["delta"] = Json::Value::Int64(static_cast<Json::Int64>(after)
					- static_cast<Json::Int64>(m_memoryBefore));
				result["per_frame"] = Json::Value::Int64(
					(static_cast<Json::Int64>(after) - static_cast<Json::Int64>(m_memoryBefore))
					/ std::max<long long>(1, m_stepFrames));
				m_memoryCheck = false;
				WriteMutatingResult(m_stepId, result, "memory.check", m_stepParams, m_pendingStepKey);
			}
			else
			{
				result["frames"] = Json::Value::Int64(m_stepFrames);
				result["frame"] = Json::Value::Int64(m_frame);
				result["sim_time"] = m_simTime;
				result["dt"] = m_stepDt;
				WriteMutatingResult(m_stepId, result, "time.step", m_stepParams, m_pendingStepKey);
			}
			AfterCompleted();
			m_stepId = Json::Value();
			m_stepParams = Json::Value();
			m_pendingStepKey.clear();
		}
	}

	void AgentServer::NotifyEngineError(const std::string& message)
	{
		GetInstance()->WriteEngineError(message);
	}

	void AgentServer::WriteNotification(const std::string& method, const Json::Value& params)
	{
		Json::Value notification;
		notification["jsonrpc"] = "2.0";
		notification["method"] = method;
		notification["params"] = params;
		Json::StreamWriterBuilder builder;
		builder["indentation"] = "";
		const std::string text = Json::writeString(builder, notification);
		std::lock_guard<std::mutex> lock(m_writeMutex);
		std::cout << text << "\n";
		std::cout.flush();
	}

	void AgentServer::WriteEngineError(const std::string& message)
	{
		// Crash bundle: message + recent commands + a runnable repro scenario.
		Json::Value report;
		report["schema_version"] = 1;
		report["frame"] = Json::Value::Int64(m_frame);
		report["message"] = message;
		Json::Value commands(Json::arrayValue);
		const std::size_t keep = 20;
		const std::size_t start = m_journal.size() > keep ? m_journal.size() - keep : 0;
		for (std::size_t i = start; i < m_journal.size(); ++i)
		{
			Json::Value c;
			c["seq"] = Json::Value::UInt64(m_journal[i].seq);
			c["method"] = m_journal[i].method;
			c["params"] = m_journal[i].params;
			commands.append(c);
		}
		report["commands"] = commands;

		Json::Value repro;
		repro["name"] = "crash_repro";
		Json::Value steps(Json::arrayValue);
		for (const auto& c : commands)
		{
			Json::Value step;
			step["tool"] = c["method"];
			step["params"] = c["params"];
			steps.append(step);
		}
		Json::Value crashStep;
		crashStep["tool"] = "time.step";
		crashStep["params"]["frames"] = 1;
		steps.append(crashStep);
		repro["steps"] = steps;

		const fs::path dir = fs::absolute("captures");
		fs::create_directories(dir);
		const std::string base = "crash_" + std::to_string(m_frame);
		const fs::path reportPath = dir / (base + ".json");
		const fs::path reproPath = dir / (base + "_repro.json");
		Json::StreamWriterBuilder writer;
		writer["indentation"] = "  ";
		{
			std::ofstream out(reportPath);
			out << Json::writeString(writer, report);
		}
		{
			std::ofstream out(reproPath);
			out << Json::writeString(writer, repro);
		}

		Json::Value notification;
		notification["jsonrpc"] = "2.0";
		notification["method"] = "engine.error";
		notification["params"]["code"] = "engine_exception";
		notification["params"]["message"] = message;
		notification["params"]["report"] = reportPath.string();
		notification["params"]["repro"] = reproPath.string();
		Json::StreamWriterBuilder builder;
		builder["indentation"] = "";
		const std::string text = Json::writeString(builder, notification);
		std::lock_guard<std::mutex> lock(m_writeMutex);
		std::cout << text << "\n";
		std::cout.flush();
	}

	void AgentServer::AfterCompleted()
	{
		if (m_exitAfter > 0)
		{
			++m_completed;
			ENGINE_DEBUG("agent: completed {0}/{1} requests", m_completed, m_exitAfter);
			if (m_completed >= m_exitAfter) RequestQuit();
		}
	}

	void AgentServer::ExitNow()
	{
		std::cout.flush();
		std::fflush(nullptr);
#if !defined(_WIN32)
		if (s_profileExit) _mcleanup();
#endif
		std::_Exit(0);
	}

	void AgentServer::RequestQuit()
	{
		ENGINE_DEBUG("agent: quit requested after {0} requests", m_completed);
		ExitNow();
	}

	void AgentServer::WriteMutatingResult(const Json::Value& id, const Json::Value& result,
	                                      const std::string& method, const Json::Value& params,
	                                      const std::string& idempotencyKey)
	{
		JournalEntry entry;
		entry.seq = m_nextSeq++;
		entry.method = method;
		entry.params = params;
		entry.result = result;
		entry.timestamp = std::chrono::duration<double>(
			std::chrono::system_clock::now().time_since_epoch()).count();
		m_journal.push_back(entry);
		while (m_journal.size() > 10000) m_journal.pop_front();
		if (!idempotencyKey.empty()) m_idempotent[idempotencyKey] = result;
		WriteResponse(id, result);
	}

	Json::Value AgentServer::JournalQuery(const Json::Value& params)
	{
		const std::uint64_t since = params.get("since", 0).asUInt64();
		const std::uint64_t limit = std::min<std::uint64_t>(params.get("limit", 50).asUInt64(), 500);

		Json::Value entries(Json::arrayValue);
		std::uint64_t cursor = since;
		for (const auto& entry : m_journal)
		{
			if (entry.seq <= since) continue;
			if (entries.size() >= limit) break;
			Json::Value e;
			e["seq"] = Json::Value::UInt64(entry.seq);
			e["method"] = entry.method;
			e["params"] = entry.params;
			e["result"] = entry.result;
			e["time"] = entry.timestamp;
			if (entry.params.isObject() && entry.params.isMember("owner"))
				e["owner"] = entry.params["owner"];
			entries.append(e);
			cursor = entry.seq;
		}

		Json::Value result;
		result["entries"] = entries;
		result["next_cursor"] = Json::Value::UInt64(cursor);
		return result;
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
		return ErrorCatalog::Make(code, message, hint);
	}
}
