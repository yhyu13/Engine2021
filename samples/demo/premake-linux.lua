-- Linux/gmake2 build for the LongMarch Engine + Demo sample.
-- Coexists with the MSVC generate-project.lua; nothing here is used on Windows.
--
--   ./generate-project.sh          # generate Makefiles
--   make -j$(nproc) config=debug   # build
--   ./run-linux.sh                 # stage assets and launch

require "utility"

workspace "Demo"
	architecture "x86_64"
	startproject "application"
	location "."

	configurations { "Debug", "Release", "Profile" }

outputdir = "%{cfg.buildcfg}"

cwd = preferred_path(os.getenv("PWD") or io.popen("cd"):read())
enginedir = compact_path(cwd .. "/../../engine")
local externals = enginedir .. "/external"
local vendors = enginedir .. "/vendors"

-- Local prefix produced by ../../scripts/setup-linux.sh (assimp .deb extracted)
local assimp_prefix = vendors .. "/assimp-linux/usr"

-- ---------------------------------------------------------------------------
-- vendored libraries
-- ---------------------------------------------------------------------------

project "glad"
	location (externals .. "/glad")
	kind "StaticLib"
	language "C"
	targetdir (externals .. "/glad/bin")
	objdir (externals .. "/glad/bin-int")
	files { externals .. "/glad/src/glad.c", externals .. "/glad/include/**.h" }
	includedirs { externals .. "/glad/include" }

project "glfw"
	location (externals .. "/glfw")
	kind "StaticLib"
	language "C"
	targetdir (externals .. "/glfw/bin")
	objdir (externals .. "/glfw/bin-int")
	local g = externals .. "/glfw"
	files {
		g .. "/src/context.c", g .. "/src/init.c", g .. "/src/input.c", g .. "/src/monitor.c",
		g .. "/src/window.c", g .. "/src/vulkan.c",
		g .. "/src/linux_joystick.c", g .. "/src/posix_thread.c", g .. "/src/posix_time.c",
		g .. "/src/x11_init.c", g .. "/src/x11_monitor.c", g .. "/src/x11_window.c",
		g .. "/src/xkb_unicode.c", g .. "/src/glx_context.c", g .. "/src/egl_context.c",
		g .. "/src/osmesa_context.c",
		g .. "/include/**.h",
	}
	includedirs { g .. "/include", g .. "/linux-config" }
	defines { "_GLFW_X11" }
	links { "X11", "dl", "pthread", "m" }

project "soil2"
	location (externals .. "/SOIL2")
	kind "StaticLib"
	language "C"
	targetdir (externals .. "/SOIL2/bin")
	objdir (externals .. "/SOIL2/bin-int")
	files { externals .. "/SOIL2/**.h", externals .. "/SOIL2/**.c" }
	defines { "SOIL2", "GLFW_INCLUDE_NONE" }
	links { "GL" }

project "imgui"
	location (externals .. "/imgui/imgui")
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	targetdir (externals .. "/imgui/imgui/bin")
	objdir (externals .. "/imgui/imgui/bin-int")
	local i = externals .. "/imgui/imgui"
	files {
		i .. "/imconfig.h", i .. "/imgui.h", i .. "/imgui.cpp", i .. "/imgui_demo.cpp", i .. "/imgui_draw.cpp",
		i .. "/imgui_internal.h", i .. "/imgui_tables.cpp", i .. "/imgui_widgets.cpp",
		i .. "/imstb_rectpack.h", i .. "/imstb_textedit.h", i .. "/imstb_truetype.h",
	}
	includedirs { i }

project "Lua540"
	location (externals .. "/lua540/src")
	kind "StaticLib"
	language "C"
	targetdir (externals .. "/lua540/src/bin")
	objdir (externals .. "/lua540/src/bin-int")
	local l = externals .. "/lua540/src"
	files { l .. "/*.h", l .. "/*.c" }
	removefiles { l .. "/lua.c", l .. "/luac.c" }

project "jsoncpp"
	location (externals .. "/jsoncpp")
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	targetdir (externals .. "/jsoncpp/bin")
	objdir (externals .. "/jsoncpp/bin-int")
	files { externals .. "/jsoncpp/include/json/**.h", externals .. "/jsoncpp/src/lib_json/**.h", externals .. "/jsoncpp/src/lib_json/**.cpp", externals .. "/jsoncpp/src/lib_json/**.inl" }
	includedirs { externals .. "/jsoncpp/include" }

project "tileson"
	location (externals .. "/tileson")
	kind "StaticLib"
	language "C++"
	cppdialect "C++17"
	targetdir (externals .. "/tileson/bin")
	objdir (externals .. "/tileson/bin-int")
	files { externals .. "/tileson/TilesonConfig.h", externals .. "/tileson/include/**.h", externals .. "/tileson/include/**.hpp", externals .. "/tileson/include/**.cpp" }
	includedirs { externals .. "/tileson/include" }
	forceincludes { "cstdint", "cstring" }

-- ---------------------------------------------------------------------------
-- engine
-- ---------------------------------------------------------------------------

project "engine"
	location (enginedir)
	kind "StaticLib"
	language "C++"
	cppdialect "C++20"
	targetdir (enginedir .. "/bin")
	objdir (enginedir .. "/bin-int")
	files {
		enginedir .. "/source/**.h",
		enginedir .. "/source/**.inl",
		enginedir .. "/source/**.cpp",
	}
	-- Win32 ReadDirectoryChangesW watcher; editor-only, no Linux implementation yet
	removefiles { enginedir .. "/source/engine/core/file-system/FileWatcher.cpp" }
	-- FMOD ships Windows binaries only; AudioManagerLinux.cpp provides silent stubs
	removefiles { enginedir .. "/source/engine/audio/AudioManager.cpp" }
	includedirs {
		enginedir .. "/source",
		externals,
		vendors,
		vendors .. "/glm",
		vendors .. "/spdlog/include",
		vendors .. "/phmap/include",
		vendors .. "/blaze/include",
		vendors .. "/sol2/include",
		vendors .. "/Fast-BVH/include",
		vendors .. "/miniz-cpp",
		-- Debian Assimp 5.0.1 headers must win: the bundled headers are newer
		-- (aiBone gained mArmature/mNode) and would break ABI with the 5.0.1 .so
		assimp_prefix .. "/include",
		vendors .. "/assimp/include",
		vendors .. "/fmod/api/core/inc",
		vendors .. "/fmod/api/fsbank/inc",
		vendors .. "/fmod/api/studio/inc",
		externals .. "/imgui",
		externals .. "/glad/include",
		externals .. "/glfw/include",
		externals .. "/SOIL2",
		externals .. "/imgui/imgui",
		externals .. "/lua540/src",
		externals .. "/jsoncpp/include",
		externals .. "/tileson/include",
		externals .. "/Remotery/lib",
	}
	libdirs { assimp_prefix .. "/lib/x86_64-linux-gnu" }
	links {
		"glad", "glfw", "soil2", "imgui", "Lua540", "jsoncpp", "tileson",
		"assimp", "GL", "vulkan", "X11", "dl", "pthread", "m",
	}
	defines {
		"GLFW_INCLUDE_NONE",
		"DEBUG_DRAW",
		"MULTITHREAD_UPDATE",
		"WCHAR_UTF8_CHAR_CONV",
		"GAMEWORLD_UPDATE_READ_ONLY",
		"RMT_ENABLED=0",
	}
	filter "configurations:Debug"
		symbols "On"
		optimize "Debug"
		flags { "MultiProcessorCompile" }
		vectorextensions "AVX2"
		buildoptions { "-Wno-changes-meaning", "-Wno-deprecated-declarations", "-frandom-seed=longmarch2026" }
	filter "configurations:Release"
		optimize "Speed"
		flags { "MultiProcessorCompile" }
		vectorextensions "AVX2"
		buildoptions { "-Wno-changes-meaning", "-Wno-deprecated-declarations", "-frandom-seed=longmarch2026" }
	filter "configurations:Profile"
		optimize "Speed"
		symbols "On"
		flags { "MultiProcessorCompile" }
		vectorextensions "AVX2"
		buildoptions { "-pg", "-Wno-changes-meaning", "-Wno-deprecated-declarations", "-frandom-seed=longmarch2026" }
		linkoptions { "-pg" }

-- ---------------------------------------------------------------------------
-- sample application
-- ---------------------------------------------------------------------------

project "application"
	location (cwd .. "/application")
	kind "ConsoleApp"
	language "C++"
	cppdialect "C++20"
	targetname "Demo"
	targetdir ("bin/%{cfg.buildcfg}")
	objdir ("bin-int/%{cfg.buildcfg}")
	debugdir ("bin/%{cfg.buildcfg}")
	files {
		"application/source/**.h",
		"application/source/**.inl",
		"application/source/**.cpp",
	}
	includedirs {
		"application/source",
		enginedir .. "/source",
		externals,
		vendors,
		vendors .. "/glm",
		vendors .. "/spdlog/include",
		vendors .. "/phmap/include",
		vendors .. "/blaze/include",
		vendors .. "/sol2/include",
		vendors .. "/Fast-BVH/include",
		vendors .. "/miniz-cpp",
		-- Debian Assimp 5.0.1 headers must win: the bundled headers are newer
		-- (aiBone gained mArmature/mNode) and would break ABI with the 5.0.1 .so
		assimp_prefix .. "/include",
		vendors .. "/assimp/include",
		vendors .. "/fmod/api/core/inc",
		vendors .. "/fmod/api/fsbank/inc",
		vendors .. "/fmod/api/studio/inc",
		externals .. "/imgui",
		externals .. "/glad/include",
		externals .. "/glfw/include",
		externals .. "/SOIL2",
		externals .. "/imgui/imgui",
		externals .. "/lua540/src",
		externals .. "/jsoncpp/include",
		externals .. "/tileson/include",
		externals .. "/Remotery/lib",
	}
	libdirs { assimp_prefix .. "/lib/x86_64-linux-gnu" }
	links {
		"engine", "glad", "glfw", "soil2", "imgui", "Lua540", "jsoncpp", "tileson",
		"assimp", "minizip", "GL", "vulkan", "X11", "dl", "pthread", "m",
	}
	linkoptions { "-Wl,-rpath," .. assimp_prefix .. "/lib/x86_64-linux-gnu" }
	defines {
		"DEBUG_DRAW",
		"MULTITHREAD_UPDATE",
		"WCHAR_UTF8_CHAR_CONV",
		"GAMEWORLD_UPDATE_READ_ONLY",
		"RMT_ENABLED=0",
	}
	filter "configurations:Debug"
		symbols "On"
		optimize "Debug"
		flags { "MultiProcessorCompile" }
		vectorextensions "AVX2"
		buildoptions { "-Wno-changes-meaning", "-Wno-deprecated-declarations", "-frandom-seed=longmarch2026" }
	filter "configurations:Release"
		optimize "Speed"
		flags { "MultiProcessorCompile" }
		vectorextensions "AVX2"
		buildoptions { "-Wno-changes-meaning", "-Wno-deprecated-declarations", "-frandom-seed=longmarch2026" }
	filter "configurations:Profile"
		optimize "Speed"
		symbols "On"
		flags { "MultiProcessorCompile" }
		vectorextensions "AVX2"
		buildoptions { "-pg", "-Wno-changes-meaning", "-Wno-deprecated-declarations", "-frandom-seed=longmarch2026" }
		linkoptions { "-pg" }
