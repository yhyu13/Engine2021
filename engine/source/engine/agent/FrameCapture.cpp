#include "engine-precompiled-header.h"
#include "FrameCapture.h"

#include "engine/Engine.h"
#include "engine/window/Window.h"

#include <cstdlib>
#include <vector>

namespace longmarch
{
	namespace
	{
		bool ValidateRelative(const std::string& path, std::string& error)
		{
			if (path.empty())
			{
				error = "path is empty";
				return false;
			}
			const fs::path p(path);
			if (p.is_absolute())
			{
				error = "path must be relative to the working directory";
				return false;
			}
			for (const auto& part : p)
			{
				if (part == "..")
				{
					error = "path may not contain '..'";
					return false;
				}
			}
			return true;
		}
	}

	bool FrameCapture::CapturePng(const std::string& relativePath, Result& out, std::string& error)
	{
		if (!ValidateRelative(relativePath, error)) return false;
		const fs::path requested(relativePath);
		if (requested.extension() != ".png")
		{
			error = "path must end with .png";
			return false;
		}

		auto window = Engine::GetWindow();
		if (!window)
		{
			error = "no window";
			return false;
		}
		const int width = static_cast<int>(window->GetWidth());
		const int height = static_cast<int>(window->GetHeight());
		if (width <= 0 || height <= 0)
		{
			error = "invalid framebuffer size";
			return false;
		}

		std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
		// Read the completed back buffer just before the window swap. Bind the
		// default read framebuffer so glReadBuffer(GL_BACK) is valid, then clear
		// any error the probe generated so later draws are not blamed for it.
		GLint prevReadFbo = 0;
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glReadBuffer(GL_BACK);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(prevReadFbo));
		while (glGetError() != GL_NO_ERROR) {}

		// Rows arrive top-down on this GLX path (verified against the live view).
		const unsigned char* flipped = pixels.data();

		// The unrendered letterbox is transparent (alpha 0); scene pixels are opaque.
		auto isTransparent = [&](std::size_t i) { return flipped[i + 3] < 8; };
		auto rowIsTransparent = [&](int y)
		{
			const std::size_t base = static_cast<std::size_t>(y) * width * 4;
			std::size_t n = 0;
			for (int x = 0; x < width; ++x) if (isTransparent(base + static_cast<std::size_t>(x) * 4)) ++n;
			return n >= static_cast<std::size_t>(width) * 99 / 100;
		};
		int top = 0, bottom = height - 1;
		while (top < bottom && rowIsTransparent(top)) ++top;
		while (bottom > top && rowIsTransparent(bottom)) --bottom;

		int left = 0, right = width - 1;
		auto colIsTransparent = [&](int x)
		{
			std::size_t n = 0;
			for (int y = top; y <= bottom; ++y)
				if (isTransparent((static_cast<std::size_t>(y) * width + x) * 4)) ++n;
			return n >= static_cast<std::size_t>(bottom - top + 1) * 99 / 100;
		};
		while (left < right && colIsTransparent(left)) ++left;
		while (right > left && colIsTransparent(right)) --right;

		const int cw = right - left + 1;
		const int ch = bottom - top + 1;
		std::vector<unsigned char> cropped;
		const unsigned char* imageData = flipped;
		if (cw != width || ch != height)
		{
			cropped.resize(static_cast<std::size_t>(cw) * ch * 4);
			for (int y = 0; y < ch; ++y)
			{
				std::memcpy(cropped.data() + static_cast<std::size_t>(y) * cw * 4,
				            flipped + ((static_cast<std::size_t>(top + y) * width + left) * 4),
				            static_cast<std::size_t>(cw) * 4);
			}
			imageData = cropped.data();
		}

		std::size_t nonBlack = 0;
		const std::size_t pixelCount = static_cast<std::size_t>(cw) * ch;
		for (std::size_t i = 0; i < pixelCount; ++i)
		{
			const unsigned char* px = imageData + i * 4;
			if (px[0] || px[1] || px[2]) ++nonBlack;
		}

		const fs::path absolute = fs::absolute(requested);
		if (absolute.has_parent_path())
		{
			fs::create_directories(absolute.parent_path());
		}
		if (!SOIL_save_image(absolute.string().c_str(), SOIL_SAVE_TYPE_PNG, cw, ch, 4, imageData))
		{
			error = "SOIL_save_image failed for " + absolute.string();
			return false;
		}

		out.width = cw;
		out.height = ch;
		out.nonBlackPixels = nonBlack;
		out.absolutePath = absolute.string();
		return true;
	}

	bool FrameCapture::ReadRegion(int x, int y, int width, int height, ReadResult& out, std::string& error)
	{
		auto window = Engine::GetWindow();
		if (!window) { error = "no window"; return false; }
		const int fbW = static_cast<int>(window->GetWidth());
		const int fbH = static_cast<int>(window->GetHeight());
		if (width <= 0 || height <= 0 || x < 0 || y < 0 || x + width > fbW || y + height > fbH)
		{
			error = "region outside the framebuffer";
			return false;
		}
		std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
		GLint prevReadFbo = 0;
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glReadBuffer(GL_BACK);
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
		glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(prevReadFbo));
		while (glGetError() != GL_NO_ERROR) {}

		double sums[4] = { 0, 0, 0, 0 };
		for (std::size_t i = 0; i < pixels.size(); i += 4)
		{
			for (int c = 0; c < 4; ++c) sums[c] += pixels[i + c];
		}
		const double count = static_cast<double>(width) * height;
		for (int c = 0; c < 4; ++c) out.average[c] = static_cast<float>(sums[c] / count);
		const std::size_t center = (static_cast<std::size_t>(height / 2) * width + width / 2) * 4;
		for (int c = 0; c < 4; ++c) out.center[c] = pixels[center + c];
		out.width = width;
		out.height = height;
		return true;
	}

	bool FrameCapture::ComparePng(const std::string& relativeA, const std::string& relativeB,
	                              int tolerance, CompareResult& out, std::string& error)
	{
		if (!ValidateRelative(relativeA, error) || !ValidateRelative(relativeB, error)) return false;

		int wa = 0, ha = 0, ca = 0, wb = 0, hb = 0, cb = 0;
		unsigned char* a = SOIL_load_image(fs::absolute(relativeA).string().c_str(),
		                                   &wa, &ha, &ca, SOIL_LOAD_RGBA);
		if (!a) { error = "cannot load " + relativeA; return false; }
		unsigned char* b = SOIL_load_image(fs::absolute(relativeB).string().c_str(),
		                                   &wb, &hb, &cb, SOIL_LOAD_RGBA);
		if (!b) { SOIL_free_image_data(a); error = "cannot load " + relativeB; return false; }
		if (wa != wb || ha != hb)
		{
			SOIL_free_image_data(a);
			SOIL_free_image_data(b);
			error = "image sizes differ";
			return false;
		}

		out.width = wa;
		out.height = ha;
		out.x0 = wa; out.y0 = ha; out.x1 = -1; out.y1 = -1;
		for (int y = 0; y < ha; ++y)
		{
			for (int x = 0; x < wa; ++x)
			{
				const std::size_t i = (static_cast<std::size_t>(y) * wa + x) * 4;
				int diff = 0;
				for (int c = 0; c < 3; ++c)
				{
					const int d = std::abs(static_cast<int>(a[i + c]) - static_cast<int>(b[i + c]));
					if (d > diff) diff = d;
				}
				if (diff > tolerance)
				{
					++out.changedPixels;
					if (x < out.x0) out.x0 = x;
					if (x > out.x1) out.x1 = x;
					if (y < out.y0) out.y0 = y;
					if (y > out.y1) out.y1 = y;
				}
			}
		}
		out.percent = 100.0 * static_cast<double>(out.changedPixels)
		            / static_cast<double>(wa) / static_cast<double>(ha);
		SOIL_free_image_data(a);
		SOIL_free_image_data(b);
		return true;
	}
}
