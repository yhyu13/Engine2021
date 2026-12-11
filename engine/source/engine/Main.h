#pragma once

#include "engine/core/exception/EngineException.h"
#include "engine/core/EngineCore.h"
#include "engine/agent/AgentServer.h"

#ifndef _SHIPPING
#pragma comment(linker, "/SUBSYSTEM:console")
#else
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
#endif

extern longmarch::Engine* longmarch::CreateEngineApplication();

int main(int argc, char** argv)
{
	bool agentMode = false;
	for (int i = 1; i < argc; ++i)
	{
		if (std::string(argv[i]) == "--agent") agentMode = true;
	}
	// Keep stdout clean for JSON-RPC in agent mode.
	longmarch::Logger::SetUseStderrSink(agentMode);

	Engine* engine = longmarch::CreateEngineApplication();
	try
	{
		engine->Init();
		if (agentMode)
		{
			longmarch::Engine::SetPaused(true);
			longmarch::AgentServer::GetInstance()->Start();
			engine->PreUpdate().Connect([]() { longmarch::AgentServer::GetInstance()->Poll(); });
			engine->PreRender().Connect([]() { longmarch::AgentServer::GetInstance()->OnPreSwap(); });
			engine->PostRenderUpdate().Connect([]() { longmarch::AgentServer::GetInstance()->OnFrameEnd(); });
		}
		engine->Run();
		longmarch::AgentServer::GetInstance()->Stop();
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
