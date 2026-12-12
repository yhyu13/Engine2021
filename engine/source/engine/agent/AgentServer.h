#pragma once

#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <memory>

#include <json/json.h>

#include "ComponentRegistry.h"
#include "engine/math/Geommath.h"
#include "FrameCapture.h"

namespace longmarch
{
	/**
	 * Line-delimited JSON-RPC 2.0 server for agent clients (AF-001).
	 *
	 * Requests arrive on stdin from a reader thread. Read-only session calls
	 * (session.handshake, tools.list) are answered immediately; anything that
	 * touches engine state is queued and executed on the main thread from
	 * Poll(), which the engine loop calls at frame start.
	 */
	class AgentServer
	{
	public:
		static AgentServer* GetInstance();
		inline static bool s_profileExit{ false };
		inline static void SetProfileExit(bool v) { s_profileExit = v; }

		// Start listening on stdin. Call after Engine::Init().
		// exitAfter > 0 exits once that many main-thread requests completed.
		void Start(int exitAfter = 0);
		void Stop();
		bool IsRunning() const { return m_running.load(); }

		// Emit a JSON-RPC notification for a fatal engine error (graceful mode).
		static void NotifyEngineError(const std::string& message);
		// Main thread: drain queued requests.
		void Poll();
		// Main thread: read the back buffer before the window swap.
		void OnPreSwap();
		// Main thread: frame accounting for time.step.
		void OnFrameEnd();

	private:
		AgentServer() = default;
		~AgentServer();

		void ReaderLoop();
		void HandleImmediate(const Json::Value& request);
		void HandleOnMainThread(const Json::Value& request);
		void Dispatch(const Json::Value& request);

		void WriteResponse(const Json::Value& id, const Json::Value& result);
		static void ExitNow();
		void AfterCompleted();
		void RequestQuit();
		void WriteMutatingResult(const Json::Value& id, const Json::Value& result,
		                         const std::string& method, const Json::Value& params,
		                         const std::string& idempotencyKey);
		Json::Value JournalQuery(const Json::Value& params);
		void WriteEngineError(const std::string& message);
		void WriteNotification(const std::string& method, const Json::Value& params);
		void WriteError(const Json::Value& id, const std::string& code,
		                const std::string& message, const std::string& hint);
		static Json::Value MakeError(const std::string& code, const std::string& message,
		                             const std::string& hint);

		static Json::Value ToolList();

	private:
		std::thread m_reader;
		std::atomic<bool> m_running{ false };
		std::atomic<bool> m_stopRequested{ false };

		std::mutex m_queueMutex;
		std::deque<Json::Value> m_queue;

		std::mutex m_writeMutex;

		// time.step state (main thread only)
		bool m_stepActive{ false };
		Json::Value m_stepId;
		Json::Value m_stepParams;
		long long m_stepRemaining{ 0 };
		long long m_stepFrames{ 0 };
		double m_stepDt{ 1.0 / 60.0 };
		long long m_frame{ 0 };
		double m_simTime{ 0.0 };

		// Command journal + idempotency (AF-003/004)
		struct JournalEntry
		{
			std::uint64_t seq{ 0 };
			std::string method;
			Json::Value params;
			Json::Value result;
			double timestamp{ 0.0 };
		};
		std::deque<JournalEntry> m_journal;
		std::uint64_t m_nextSeq{ 1 };
		std::unordered_map<std::string, Json::Value> m_idempotent;
		std::string m_pendingStepKey;

		struct AsyncJob
		{
			std::uint64_t id{ 0 };
			std::string tool;
			std::string state{ "running" };
			Json::Value result;
			std::string error;
			std::atomic<bool> cancel{ false };
		};
		std::mutex m_jobsMutex;
		std::unordered_map<std::uint64_t, std::shared_ptr<AsyncJob>> m_jobs;
		std::uint64_t m_nextJob{ 1 };
		bool m_quitPending{ false };
		int m_exitAfter{ 0 };
		int m_completed{ 0 };
		bool m_grantedDestructive{ false };
		std::uint64_t m_maxEntities{ 0 }; // 0 = unlimited
		std::string m_sessionId{ "local" };
		bool m_replayActive{ false };
		Json::Value m_replayDoc;
		std::size_t m_replayIndex{ 0 };
		std::size_t m_replayApplied{ 0 };
		std::size_t m_replaySkipped{ 0 };
		Json::Value m_replayId;
		Json::Value m_replayParams;
		std::string m_replayKey;
		void ProcessReplay();
		std::map<std::string, Json::Value> m_sessionWorlds;
		std::map<std::string, Json::Value> m_historyDocs;
		std::map<std::string, std::string> m_historyHashes;
		std::map<std::string, long long> m_historyFrames;
		Json::Value m_isolationBaseline;
		bool m_hasIsolationBaseline{ false };
		std::string m_hookCode;
		bool m_vetoOnce{ false };
		bool m_memoryCheck{ false };
		std::size_t m_memoryBefore{ 0 };
		std::uint64_t m_frameSeed{ 0 };
		bool m_frameSeedActive{ false };
		std::map<std::uint32_t, std::string> m_leases;
		std::map<std::string, LongMarch_Vector<std::uint32_t>> m_selections;

		struct AgentEvent
		{
			std::uint64_t seq{ 0 };
			std::string type;
			double time{ 0.0 };
			Json::Value data;
		};
		std::deque<AgentEvent> m_events;
		std::uint64_t m_nextEvent{ 1 };
		std::set<std::string> m_eventTypes;
		struct Proposal
		{
			std::uint64_t id{ 0 };
			std::string name;
			std::string owner;
			LongMarch_Vector<ComponentRegistry::PatchOp> ops;
		};
		std::map<std::uint64_t, Proposal> m_proposals;
		std::uint64_t m_nextProposal{ 1 };
		bool m_watchdogEnabled{ false };
		double m_maxFrameMs{ 5000.0 };
		std::uint64_t m_watchdogCount{ 0 };
		double m_lastWatchdogMs{ 0.0 };
		std::vector<int> m_autoReleaseKeys;
		bool m_autoReleaseRestorePaused{ false };

		// frame.capture state (main thread only)
		bool m_capturePending{ false };
		bool m_captureRestorePaused{ false };
		Json::Value m_captureId;
		std::string m_capturePath;
		bool m_thumbnailRestore{ false };
		Entity m_thumbnailCamera;
		Entity m_thumbTarget;
		Vec3f m_thumbTargetPos;
		Vec3f m_thumbCamPos;
		Quaternion m_thumbCamRot;
		std::vector<std::pair<Entity, bool>> m_thumbHidden;

		bool m_readPending{ false };
		bool m_readRestorePaused{ false };
		Json::Value m_readId;
		int m_readX{ 0 }, m_readY{ 0 }, m_readW{ 0 }, m_readH{ 0 };
		FrameCapture::ReadResult m_readResult;

		struct OverlayText
		{
			std::string text;
			float x, y, scale;
			unsigned char r, g, b;
			int frames;
		};
		std::vector<OverlayText> m_overlayTexts;
		unsigned int m_textProgram{ 0 };
		unsigned int m_textTexture{ 0 };
		unsigned int m_textVao{ 0 };
		unsigned int m_textVbo{ 0 };
		void DrawOverlayText();

		struct DebugLine
		{
			float x0, y0, x1, y1;
			float r, g, b;
		};
		std::vector<DebugLine> m_debugLines;
		int m_debugFrames{ 0 };
		unsigned int m_debugProgram{ 0 };
		unsigned int m_debugVao{ 0 };
		unsigned int m_debugVbo{ 0 };
		void DrawDebugLines();

		unsigned int m_gpuQuery{ 0 };
		bool m_gpuQueryActive{ false };
		bool m_gpuQueryEnded{ false };
		bool m_gpuTimerReady{ false };
		double m_lastGpuMs{ 0.0 };
		bool m_captureHasImage{ false };
		int m_captureWidth{ 0 };
		int m_captureHeight{ 0 };
		unsigned long long m_captureNonBlack{ 0 };
		std::string m_captureAbsPath;
		std::string m_captureError;
	};
}
