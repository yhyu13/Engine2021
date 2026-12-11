#pragma once

#include <cstddef>
#include <string>

namespace longmarch
{
	/**
	 * Default-framebuffer capture for agents (AF-065).
	 * Reads the presented frame (GL_FRONT after swap) and writes PNG via SOIL2.
	 */
	struct FrameCapture
	{
		struct Result
		{
			int width{ 0 };
			int height{ 0 };
			std::size_t nonBlackPixels{ 0 };
			std::string absolutePath;
		};

		//! Rejects absolute paths and any ".." component; writes under cwd.
		static bool CapturePng(const std::string& relativePath, Result& out, std::string& error);

		struct CompareResult
		{
			int width{ 0 };
			int height{ 0 };
			std::size_t changedPixels{ 0 };
			double percent{ 0.0 };
			int x0{ 0 }, y0{ 0 }, x1{ 0 }, y1{ 0 };
		};

		struct ReadResult
		{
			int width{ 0 };
			int height{ 0 };
			float average[4]{ 0, 0, 0, 0 };
			unsigned char center[4]{ 0, 0, 0, 0 };
		};

		//! Read a back-buffer region (pre-swap) and return average/center colors.
		static bool ReadRegion(int x, int y, int width, int height, ReadResult& out, std::string& error);

		//! Per-pixel max-channel diff above tolerance; bbox of changed pixels.
		static bool ComparePng(const std::string& relativeA, const std::string& relativeB,
		                       int tolerance, CompareResult& out, std::string& error);
	};
}
