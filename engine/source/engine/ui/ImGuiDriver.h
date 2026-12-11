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

		//! Draw text on the foreground layer for a number of frames (AF-070).
		static void AddOverlayText(const std::string& text, float x, float y,
		                           int frames, unsigned char r, unsigned char g, unsigned char b);		
	};
}

namespace ImGui
{
	//! Should call this method right after calling io.Fonts->AddFontFromFileTTF(..);
	void ENGINE_API UploadFontTexture();
}