# Implementation Plan: CPU Performance Profile and Targets

**Spec**: `specs/002-cpu-perf/spec.md`

**Branch**: `002-cpu-perf` (on top of `feature/linux-port`)

**Inputs**: `DOC/performance/cpu-profile.md`,
`samples/demo/premake-linux.lua`, `engine/source/engine/Main.h`,
`engine/source/engine/agent/AgentServer.cpp`,
`engine/source/engine/framerate-controller/FramerateController.cpp`,
`engine/source/engine/renderer/particles/ParticleSystem3D.cpp`,
`engine/source/engine/window/Window.cpp`.

## Technical context

- C++20, premake/gmake2 on Linux, GCC 13.1.0, 48 cores, AVX2.
- Frame loop: `Engine::Run` (`engine/source/engine/Engine.cpp:188`) runs
  `PreUpdate` → `EventQueueUpdate` → layer `OnUpdate` → ImGui → `LateUpdate` →
  `PreRender` → `Render` → `PostRenderUpdate` → `FramerateController::FrameEnd`.
- The demo's render pipeline is installed in `MainGameLayer.cpp:253` and runs
  four passes per frame: shadow, opaque scene, opaque lighting, transparent.
  Each pass calls back into `Scene3DComSys::RenderOpaqueObj`, so component
  lookups and culling repeat per pass and per shadow-casting light.
- Sampling: `gprof` only. `perf_event_paranoid = 3` blocks `perf`;
  `ptrace_scope = 1` blocks `valgrind`. Sampling floor is 0.01 s.
- Agent stepping is synchronous; before this work a stepped frame was paced by
  the same limiter and vsync as an interactive frame, making 1,500 frames take
  minutes instead of seconds.

## Approach

### 1. Profiling build (FR-001)

Add a third configuration to `samples/demo/premake-linux.lua`:

```
configurations { "Debug", "Release", "Profile" }
filter "configurations:Profile"
    optimize "Speed"
    symbols "On"
    vectorextensions "AVX2"
    buildoptions { "-pg", "-frandom-seed=longmarch2026", ... }
    linkoptions { "-pg" }
```

`-frandom-seed` keeps symbol hashes stable so profiles from different builds
are comparable.

### 2. Profile window (FR-002, FR-003)

- `main()` parses `--profile`, calls `moncontrol(0)` before `Engine::Init()` and
  `moncontrol(1)` after, so asset decoding does not dominate the samples.
- `AgentServer::s_profileExit` makes `ExitNow()` call `_mcleanup()` before
  `_Exit(0)`, because the agent path deliberately skips engine teardown.
- The same `ExitNow()` is now used by both `engine.quit` and the
  `--agent-exit-after` path so both flush.

### 3. Unpaced stepping (FR-004)

`time.step`, replay, capture, and read-frames all set:

```
FramerateController::SetFrameLimiterEnabled(false);
Window::SetSkipPresent(true);
```

and restore `true` / `false` in `OnFrameEnd` when the operation completes.
`Window::Render` becomes `glFlush(); return;` while skipping, which keeps the
GL commands issued but removes the swap/vsync stall. This is a profiling and
fast-step switch, not a change to the normal render path.

### 4. Workload and capture (FR-005)

A single JSON-RPC session per capture:

```
session.handshake
time.step {"frames": 1500}
engine.quit
```

Mode comes from `samples/demo/bin/Profile/engine-config.json`
(`"Startup-mode": 0` editor, `1` game). Each capture copies `gmon.out` aside
because the next run overwrites it.

### 5. Summarizer (FR-006)

`scripts/profile-summary.py` parses the gprof flat profile, divides call counts
by `--frames`, prints a markdown top-N table, and rolls rows into subsystem
buckets. It also reports the `BeginShadowing` `total µs/call` as the shadow-pass
scope, because the shadow pass is a call tree, not a leaf.

### 6. Refactors (FR-007, FR-008)

- Particle sort: replace copy-in/copy-out `std::priority_queue` with an in-place
  `std::sort` descending after sanitizing non-finite distances.
- Frame limiter: sleep for `remaining - 0.3 ms`, then yield and busy-wait the
  last 0.5%. Guard with `std::isfinite`. Return early when pacing is disabled.

### 7. Rejected experiment (FR-009)

Retaining per-vector capacity in `Renderer3D::_EndRenderBatch` measured as a
regression (`_EndRenderBatch` 0.46% → 2.74% editor, 1.77% → 8.33% runtime).
Revert it and record the numbers. `Renderer3D.cpp` must be absent from
`git diff`.

### 8. Deliverables (FR-010, FR-011, FR-012)

- `DOC/performance/cpu-profile.md`: method, both top-10 tables, bucket view,
  before/after, rejected experiment, ranked targets, limits.
- `specs/002-cpu-perf/architecture.html`: single file, inline SVG pipeline,
  editor/runtime toggle, top-10 bars, spec-kit → task → evidence strip.
- Screenshots captured headlessly and stored next to the page.

## Risks

- **Sampling noise.** 1% is roughly one sample. A rank swap of one position is
  not a result. Mitigation: compare per-call cost for the changed function and
  call counts, not just rank.
- **Inlining.** A changed function may disappear from the flat profile because
  its cost moved into a callee (`SortDepth` → `introsort`). Mitigation: report
  `total µs/call` and the callee row.
- **Confounded pre/post.** The pre-refactor capture ran with pacing enabled; the
  post capture disables it. Only the particle sort is a clean before/after.
  Mitigation: state this in the report and verify the limiter interactively.
- **Headless UI.** `ImFont::RenderText` and `ImDrawList` appear even with no
  visible window. Do not treat them as editor-only work.
- **Broken teardown.** `_mcleanup` must run while the process is still healthy.
  If a capture crashes, no `gmon.out` is written; the run is discarded.

## Verification

1. `make -j12 config=profile` succeeds and `bin/Profile/Demo` exists.
2. A 1,500-frame run completes in under 15 s and writes `gmon.out`.
3. `scripts/profile-summary.py --frames 1500 --top 10` prints both tables.
4. `scripts/test-agent-all.sh` exits 0 (22 groups / 49 scenarios).
5. `git diff --name-only` does not list `Renderer3D.cpp`.
6. The architecture page opens from `file://` with no console errors and both
   mode states render.
