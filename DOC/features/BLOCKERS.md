# Remaining Partials and Their Blockers

As of 2026-12-12 the catalog stands at 97 done, 3 partial, 0 todo. The three
partials are blocked by architecture or missing platform support rather than by
unfinished plumbing.

## AF-016 - Session isolation (leases only)

- Implemented: `session.use` selects a logical session id; leases/proposals use
  it as the default owner, so a second session cannot write a leased entity
  (`sessions.json` verifies the conflict).
- Missing: separate worlds. The engine has one `GameWorld`; the acceptance asks
  for two sessions mutating different worlds without interference.
- Next step: add per-session world instances and a layer/renderer switch keyed by
  the active session (3-5 days estimated).

## AF-060 / AF-078 - Smoke and CI matrices (Linux GL only)

- Implemented: `scripts/ci-matrix.sh` runs six cells (debug build/tooling/
  contract/smoke, release build/smoke) and writes `ci-matrix.json`.
- Missing: Vulkan and Windows rows.
- Evidence: with `window.API = 1` the engine reaches Vulkan swapchain creation,
  then fails. Two bugs were fixed on the way (missing `VulkanTexture2D` cases,
  commented JSON rejected by jsoncpp). The next failure is shader resolution
  (`forward_shader.vert` under `samples/demo`), and there is no Vulkan shader
  backend: `Shader::Create` only handles OpenGL and no `VulkanShader` exists.
- Windows: no MSVC or mingw toolchain is available in this environment.
- Next step: implement a Vulkan shader module (GLSL to SPIR-V or precompiled
  SPIR-V) and a Windows runner (multi-day effort).
