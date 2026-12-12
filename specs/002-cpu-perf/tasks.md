# Tasks: CPU Performance Profile and Targets

Legend: `[P]` can run in parallel with neighbours; `→` hard dependency.
Task IDs continue the repo-wide sequence after T-125 in
`specs/001-deterministic-agent-loop/tasks.md`.
Each task ends with a runnable check; "Done" means the check passed.

## Phase 1 — Measurement infrastructure

- [x] **T-201** Add the `Profile` configuration to
  `samples/demo/premake-linux.lua` (`-pg`, `optimize "Speed"`, symbols, AVX2,
  stable `-frandom-seed`). Done: `make -j12 config=profile` produces
  `samples/demo/bin/Profile/Demo` (705 MB).
- [x] **T-202** Parse `--profile` in `Main.h`; call `moncontrol(0)` before
  `Engine::Init()` and `moncontrol(1)` after. Done: a 1,500-frame capture shows
  no asset-loading symbols at the top of the flat profile.
- [x] **T-203** Flush `gmon.out` on the agent exit path: `AgentServer::ExitNow`
  calls `_mcleanup()` when profiling is on. Done: `gmon.out` exists after
  `engine.quit` (~3.8 MB) and `gprof` reads it.
- [x] **T-204 → T-202** Disable the frame limiter and swap-buffer presentation
  during `time.step`, replay, capture, and read-frames; restore on completion.
  Done: 1,500 stepped frames finish in ~10.2 s wall instead of 0.2–1 s/frame.
- [x] **T-205 → T-204** Make editor vs runtime selectable by
  `bin/Profile/engine-config.json` alone (`"Startup-mode": 0` / `1`). Done: two
  captures from the same binary, no rebuild.
- [x] **T-206 → T-202** Write `scripts/profile-summary.py` to parse gprof flat
  output, divide calls by the frame count, and print a top-N table plus a group
  rollup. Done: reproduces both published tables from the raw captures.

## Phase 2 — Refactors

- [x] **T-207** Replace the particle depth sort with an in-place `std::sort`
  after sanitizing non-finite distances. Done: editor `SortDepth` 96.66 →
  13.32 µs/call; runtime 63.24 → 30.06 µs/call.
- [x] **T-208 → T-204** Replace the frame limiter's whole-budget yield/busy-wait
  with sleep-until-0.3 ms plus a short yield/busy tail; return early when pacing
  is off. Done: `FrameEnd` self time is 0.00% in stepped runs; interactive CPU
  check is T-215.
- [x] **T-209** Try retaining render-batch vector capacity across frames.
  Done: rejected — `_EndRenderBatch` 0.46% → 2.74% editor and 1.77% → 8.33%
  runtime; reverted.
- [x] **T-210 → T-207, T-208, T-209** Rebuild Debug, Release and Profile after
  the revert. Done: all three binaries produced; `git diff` does not list
  `Renderer3D.cpp`.
- [x] **T-211 → T-210** Run the full agent suite. Done:
  `scripts/test-agent-all.sh` exits 0, 22/22 groups pass, 49 scenarios, no
  `FAIL` lines (`/tmp/agent-all.log`).

## Phase 3 — Evidence and targets

- [x] **T-212 → T-206** Capture and publish the editor top-10 with self %,
  µs/call, and calls/frame. Done: 2.17 s sampled / 1,500 frames;
  `AABB::VFCTest` 5.07%, 803 calls/frame.
- [x] **T-213 → T-206** Capture and publish the runtime top-10. Done: 2.26 s
  sampled / 1,500 frames; `Plane::Distance` 4.42%, 3,519 calls/frame.
- [x] **T-214** Record the rejected experiment and its numbers in the report.
  Done: `DOC/performance/cpu-profile.md` names it and states it must not be
  reintroduced without a measured win.
- [ ] **T-215 → T-208** Measure interactive CPU use for 60 s with the old spin
  and the new sleep limiter (`top`), to confirm the 193 µs/frame spin is gone.
  *Pending: stepped profiles disable the limiter, so this cannot be shown by
  gprof.*
- [x] **T-216 → T-212, T-213** Rank the next targets with measured basis and an
  estimated saving range. Done: nine targets, shadow re-traversal first.

## Phase 4 — Deliverables

- [x] **T-217 → T-212, T-213, T-214, T-216** Write
  `DOC/performance/cpu-profile.md`. Done: method, both tables, bucket view,
  before/after, ledger, ranked targets, limits.
- [x] **T-218 → T-217** Build `specs/002-cpu-perf/architecture.html` with an
  inline-SVG pipeline, editor/runtime toggle, top-10 bars, and the spec-kit
  trace; capture a headless screenshot of both states. Done: page opens from
  `file://`, toggle changes both panels, screenshots are non-blank.
- [x] **T-219 → T-211, T-217, T-218** Commit the profiling and refactor work on
  `feature/linux-port` and push. Done: `git status` clean, commit contains the
  nine source/config files plus the new docs, specs and script.

## Dependencies summary

T-201 → T-202 → T-203
T-202 → T-204 → {T-205, T-206, T-208}
T-205 → {T-212, T-213}
T-206 → {T-212, T-213, T-216}
T-207 → T-210
T-208 → T-210 → T-211
T-209 → T-210
{T-212, T-213} → {T-216, T-217}
T-217 → T-218 → T-219
T-211 → T-219

## Open items

- **T-215** is the only unverified claim: the sleep-based limiter's effect on
  interactive CPU use. The code path is not exercised by stepped captures.
- **T-219** is complete (commit `3988287`, pushed to `origin/feature/linux-port`).
