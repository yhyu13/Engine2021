# Running Engine2021 on Linux

Status: the Demo sample builds with premake5/gmake2 and runs on Linux with the
OpenGL backend (verified on Ubuntu 20.04 + GCC 13 + NVIDIA RTX 3090, 60 FPS).

![Demo running on Linux](demo-running-on-linux.jpg)

## Quick start

```bash
./scripts/build-linux.sh debug      # setup vendors + generate + build
cd samples/demo && ./run-linux.sh   # stage assets and launch
./scripts/test-linux.sh 45          # automated smoke test (45s boot/render)
```

Requirements: `premake5`, `g++` (GCC 12+), `make`, `unzip`, `python3`,
`apt-get` (used to fetch Assimp/minizip into `engine/vendors/assimp-linux`),
X11 + OpenGL drivers, and an X display.

## What the Linux build does

- `samples/demo/premake-linux.lua` is a self-contained Linux workspace; the
  MSVC `generate-project.lua` is untouched.
- Vendored deps built from source: glad, GLFW 3.3.3 (X11), SOIL2, ImGui, Lua
  5.4, jsoncpp, tileson.
- FMOD is Windows-only here, so `AudioManagerLinux.cpp` provides silent no-op
  audio on Linux.
- Remotery's bundled version is Win32-only; Linux builds set `RMT_ENABLED=0`.
- The Win32 `ReadDirectoryChangesW` file watcher is excluded on Linux.
- Assimp is Debian/Ubuntu `libassimp5` 5.0.1 fetched by
  `scripts/setup-linux.sh` (no sudo; extracted under `engine/vendors/`).

## Portability fixes worth knowing

- Allocator alignment raised from 8 to 16 bytes (glm AVX types require it).
- Bundled Assimp headers are newer than the 5.0.1 `.so`; Linux includes the
  matching Debian headers first to avoid `aiBone` ABI mismatch.
- Shader `#include` paths are trimmed of trailing spaces/CR (Win32 trims them,
  POSIX does not).
- GCC compatibility shims in `EngineCore.h`: `alignas`/`__attribute__`, secure
  CRT substitutes (`fopen_s`, `memcpy_s`, `strcpy_s`), `_CRT_WIDE`, enum-safe
  `Str()`, variadic-safe `ASSERT`.
- Case-correct includes and forward-slash paths throughout.

## Startup flake note

Rapid back-to-back launches can see GLFW report zero monitors while X/RandR
settles, which used to abort in `ImGui::NewFrame`. Window creation retries and
reinitialises GLFW, ImGui waits for a monitor, and a synthetic monitor is
inserted if none appears; five consecutive boots pass.

## Known gaps

- Audio is silent (no FMOD Linux runtime in the repository).
- Hot-reload file watcher is disabled on Linux.
- Remotery profiling is disabled.
- Vulkan backend compiles; only OpenGL has been runtime-verified.
