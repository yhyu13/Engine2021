#pragma once

#include "engine/core/exception/EngineException.h"
#include "engine/core/EngineCore.h"
#include "engine/agent/AgentServer.h"

#if !defined(_WIN32)
extern "C" void moncontrol(int);
#endif
#include "engine/core/utility/RngService.h"

#ifndef _SHIPPING
#pragma comment(linker, "/SUBSYSTEM:console")
#else
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
#endif

extern longmarch::Engine* longmarch::CreateEngineApplication();

int main(int argc, char** argv)
{
	bool agentMode = false;
	bool profileMode = false;
	int agentExitAfter = 0;
	for (int i = 1; i < argc; ++i)
	{
		if (std::string(argv[i]) == "--agent") agentMode = true;
		if (std::string(argv[i]) == "--profile") profileMode = true;
		if (std::string(argv[i]) == "--agent-exit-after" && i + 1 < argc)
		{
			agentExitAfter = std::atoi(argv[++i]);
		}
	}
	// Keep stdout clean for JSON-RPC in agent mode.
	longmarch::Logger::SetUseStderrSink(agentMode);
#if !defined(_WIN32)
	if (profileMode) moncontrol(0); // exclude asset loading from the profile
#endif

	Engine* engine = longmarch::CreateEngineApplication();
	try
	{
		engine->Init();
		if (profileMode)
		{
#if !defined(_WIN32)
			moncontrol(1); // start sampling after assets are loaded
#endif
			longmarch::AgentServer::SetProfileExit(true);
		}
		if (agentMode)
		{
			// Deterministic RNG for reproducible captures/tests unless reseeded.
			longmarch::RngService::Seed("world", 0);
			longmarch::RngService::Seed("fx", 0);
			longmarch::Engine::SetPaused(true);
			longmarch::Engine::SetDeterministicScheduling(true);
			longmarch::Engine::SetGracefulExceptions(true);
			longmarch::Engine::SetErrorHandler([](const std::string& msg) {
				longmarch::AgentServer::GetInstance()->NotifyEngineError(msg);
			});
			longmarch::AgentServer::GetInstance()->Start(agentExitAfter);
			engine->PreUpdate().Connect([]() { longmarch::AgentServer::GetInstance()->Poll(); });
			engine->PreRender().Connect([]() { longmarch::AgentServer::GetInstance()->OnPreSwap(); });
			engine->PostRenderUpdate().Connect([]() { longmarch::AgentServer::GetInstance()->OnFrameEnd(); });
		}
		engine->Run();
		longmarch::AgentServer::GetInstance()->Stop();
		if (longmarch::Engine::HadGracefulError())
		{
			// The world is in an undefined state after a fatal frame error;
			// skip teardown (which may assert) and exit cleanly.
			std::cout.flush();
			std::_Exit(0);
		}
	}
	catch (const EngineException& e)
	{
		const std::wstring eMsg = e.GetFullMessage() +
			L"\n\nException caught!";
		std::fprintf(stderr, "EXC-TYPE: %ls\nEXC-MSG: %ls\n",
		             e.GetExceptionType().c_str(), eMsg.c_str());
		ERROR_PRINT(Str(e.GetExceptionType()));
		ERROR_PRINT(Str(eMsg));
		ASSERT(false, "Engine Exception Caught, please check log");
		longmarch::Engine::ShowMessageBox(e.GetExceptionType(), eMsg);
		longmarch::Engine::SetQuit(true);
	}
	catch (const std::exception& e)
	{
		const std::string whatStr(e.what());
		const std::wstring eMsg = std::wstring(whatStr.begin(), whatStr.end()) +
			L"\n\nException caught!";
		ERROR_PRINT("Unhandled STL Exception");
		ERROR_PRINT(whatStr);
		ASSERT(false, "STL Exception Caught, please check log");
		longmarch::Engine::ShowMessageBox(wStr("Unhandled STL Exception"), eMsg);
		longmarch::Engine::SetQuit(true); 
	}
	catch (...)
	{
		ERROR_PRINT("Unhandled Exception");
		ERROR_PRINT("...");
		ASSERT(false, "Exception Caught, please check log");
		longmarch::Engine::ShowMessageBox(wStr("Unhandled Exception"), wStr("..."));
		longmarch::Engine::SetQuit(true);
	}
	delete engine;
	return 0;
}
