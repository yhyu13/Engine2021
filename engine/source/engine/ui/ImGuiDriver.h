#pragma once
#include "ImGuiUtil.h"
#include "engine/core/EngineCore.h"

namespace longmarch
{
	class ENGINE_API ImGuiDriver
	{
	public:
		static void Init();
		static void ShutDown();
		static void BeginFrame();
		static void EndFrame();

		//! Close the ImGui frame without drawing it (used for thumbnail captures).
		static void SetSkipRender(bool v);		
	};
}

namespace ImGui
{
	//! Should call this method right after calling io.Fonts->AddFontFromFileTTF(..);
	void ENGINE_API UploadFontTexture();
}