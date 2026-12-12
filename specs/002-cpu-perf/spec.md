# Feature Specification: CPU Performance Profile and Targets

**Feature Branch**: `002-cpu-perf` (on top of `feature/linux-port`)

**Created**: 2026-12-12

**Status**: Implemented (profiling + two refactors); targets proposed

**Input**: `DOC/performance/cpu-profile.md`, gprof captures on the `Profile`
configuration, and the render pipeline in
`samples/demo/application/source/layer/MainGameLayer.cpp:299`.

## Goal

Give the engine a repeatable CPU profiling loop and a ranked, evidence-backed
list of what to optimize next, for both editor and runtime mode. The loop must
run unattended over the agent protocol, exclude asset loading, and produce the
same kind of table every time so a refactor can be compared without guesswork.

## Why this is needed

The agent loop made the engine drivable without a mouse, but there was no
measurement of where CPU time goes. Without a profile, optimization is
speculation. `perf` and `valgrind` are unavailable on this machine
(`perf_event_paranoid = 3`, `ptrace_scope = 1`), so the loop has to work with
`gprof`, which needs a dedicated build configuration and a clean shutdown that
writes `gmon.out`.

## User Scenarios & Testing

### User Story 1 - Reproduce an editor profile (Priority: P1)

A developer builds the `Profile` configuration, runs the demo in agent mode with
`--profile`, steps 1,500 frames, quits, and gets a flat profile that excludes
asset loading.

**Why this priority**: No reproducible capture means every comparison is
anecdote.

**Independent Test**: From a clean build, run the documented command and confirm
`gmon.out` exists, the flat profile has more than 100 rows, and
`FramerateController::FrameEnd` is absent (pacing is disabled while stepping).

**Acceptance Scenarios**:

1. **Given** the `Profile` build, **When** `--profile` is passed, **Then**
   `moncontrol(0)` runs before `Engine::Init()` and `moncontrol(1)` after, and
   `engine.quit` writes `gmon.out` before `_Exit`.
2. **Given** a 1,500-frame step, **When** the run finishes, **Then** wall time
   is under 15 s and the sampled CPU total is between 1.5 s and 3.5 s.
3. **Given** the capture, **When** `scripts/profile-summary.py` is run, **Then**
   it prints a top-10 table with calls per frame and a group rollup.

### User Story 2 - Compare editor and runtime (Priority: P1)

A developer flips `Startup-mode` between `0` and `1`, repeats the capture, and
gets two top-10 tables whose ranks and call counts can be compared directly.

**Why this priority**: The user asked for both modes; editor-only data would
hide the runtime cost of UI, physics, and allocation.

**Independent Test**: Produce both captures and confirm that at least six
functions appear in both top-10 lists, and that calls per frame for shared
functions (for example `AABB::VFCTest` at 803) agree within rounding.

**Acceptance Scenarios**:

1. **Given** both captures, **When** the tables are compared, **Then** the
   shared functions differ by no more than one percentage point per rank.
2. **Given** a shared function, **When** calls per frame are compared, **Then**
   they match within 1%.

### User Story 3 - Verify a refactor without guessing (Priority: P1)

A developer changes one hot function, rebuilds, re-captures, and shows a lower
per-call cost for that function while other rows stay within sampling noise.

**Why this priority**: This is the whole point of the infrastructure.

**Independent Test**: The particle sort change drops editor `SortDepth` from
96.66 µs/call to 13.32 µs/call and runtime from 63.24 to 30.06; no other row
moves by more than one percentage point.

**Acceptance Scenarios**:

1. **Given** a candidate change, **When** it is measured, **Then** the report
   states before, after, and the number of calls for the changed function.
2. **Given** a change that is slower, **When** it is measured, **Then** it is
   reverted and recorded in the regression ledger instead of being kept.

### User Story 4 - Explain the result on one page (Priority: P2)

A reader who was not in the session opens one self-contained HTML page and sees
the frame pipeline, the hot nodes, the editor/runtime toggle, and how the
spec-kit artifacts connect to the evidence.

**Why this priority**: The profile is only useful if the next person can act on
it without re-reading the raw gprof output.

**Independent Test**: Open the page offline; toggle editor and runtime; confirm
no network requests and no empty panels.

**Acceptance Scenarios**:

1. **Given** the page, **When** it is opened with no network, **Then** all
   styles, scripts, and the diagram render.
2. **Given** the mode toggle, **When** it is switched, **Then** the pipeline
   heat and the top-10 table change together.
3. **Given** the spec-kit strip, **When** a node is read, **Then** it names the
   artifact and the acceptance check that produced it.

### User Story 5 - Stop a known-slow change from returning (Priority: P3)

A future contributor sees the rejected experiment and its measured numbers
before trying the same optimization.

**Independent Test**: The regression ledger names the change, the before/after
percentages, and the reason it was reverted.

## Requirements

- **FR-001** `samples/demo/premake-linux.lua` MUST define a `Profile`
  configuration with `-pg`, `optimize "Speed"`, symbols, and AVX2.
- **FR-002** `main()` MUST accept `--profile` and gate `moncontrol` around
  `Engine::Init()` so asset loading is excluded.
- **FR-003** The agent `engine.quit` path MUST flush `gmon.out` (`_mcleanup`)
  before exiting when profiling is on.
- **FR-004** Agent stepped runs MUST disable the frame limiter and swap-buffer
  presentation, and MUST restore both when the step/capture/read completes.
- **FR-005** Editor and runtime captures MUST be selectable by configuration
  alone, without a source change.
- **FR-006** `scripts/profile-summary.py` MUST parse gprof flat output, divide
  calls by a frame count, and print a top-N table plus a group rollup.
- **FR-007** `ParticleSystem3D::SortDepth` MUST sort in place and sanitize
  non-finite distances before comparing.
- **FR-008** `FramerateController::FrameEnd` MUST sleep for the bulk of the
  remaining frame instead of yielding/busy-waiting for the whole budget, and
  MUST return immediately when pacing is disabled.
- **FR-009** A reverted experiment MUST leave the affected file unmodified in
  the working tree.
- **FR-010** `DOC/performance/cpu-profile.md` MUST contain editor and runtime
  top-10 tables, call counts per frame, the before/after refactor data, and the
  limits of the method.
- **FR-011** `specs/002-cpu-perf/architecture.html` MUST be self-contained, show
  the frame pipeline with hot nodes, and link each node to a task and an
  acceptance check.
- **FR-012** The next targets MUST be ranked with a measured basis and an
  estimated saving range, labelled as estimates.

## Key Entities

- **Capture**: one `gmon.out` from one process, with a known config, mode, and
  frame count.
- **Flat row**: gprof line with self %, cumulative %, self seconds, calls,
  self µs/call, total µs/call, symbol.
- **Bucket**: coarse subsystem used for the rollup (culling, transforms, ECS,
  particles, batching, allocation, physics, ImGui, shadow, pacing).
- **Target**: a ranked optimization with measured basis, proposed change,
  estimated saving, and a verification task.

## Success Criteria

- **SC-001** A fresh `Profile` build produces `gmon.out` for a 1,500-frame run
  in under 15 s wall time.
- **SC-002** Editor and runtime each have a top-10 table with calls per frame.
- **SC-003** The particle sort is at least 2× cheaper per call in both modes.
- **SC-004** The full agent suite (22 groups / 49 scenarios) passes after the
  changes: `scripts/test-agent-all.sh` exits 0.
- **SC-005** The architecture page renders offline with no external requests.
- **SC-006** No rejected experiment remains in the working tree.
- **SC-007** Every ranked target cites the measured percentage or µs that
  motivated it.

## Out of Scope

- GPU timing (the engine already emits `GPU_TIME` scopes, but they are not
  sampled here).
- Windows and Vulkan cells (still partial per `DOC/features/STATUS.md`).
- `perf`/`valgrind` counter collection (blocked by kernel settings).
- Achieving a specific frame rate; this feature measures CPU work, not latency.
