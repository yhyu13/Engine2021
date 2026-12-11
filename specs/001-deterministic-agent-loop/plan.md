# Implementation Plan: Deterministic Agent Loop

**Spec**: `specs/001-deterministic-agent-loop/spec.md`

**Branch**: `001-deterministic-agent-loop`

**Inputs**: `DOC/features/CATALOG.md`, `DOC/features/REVIEW.md`,
`DOC/linux/PORTING.md`, existing code at `engine/source/engine/`.

## Technical context

- C++20, premake/gmake2 (Linux) and MSVC (Windows), jsoncpp available.
- Entry point: `engine/source/engine/Main.h` (currently ignores `argv`).
- Loop: `Engine::Run` at `engine/source/engine/Engine.cpp:186`; pause sleeps,
  wall-clock `dt` from `FramerateController`.
- ECS: `GameWorld` archetype storage, `EntityView()` iterates an unordered map;
  `EntityManager` IDs are sequential and reset by `RemoveAll`.
- RNG: a single global `std::mt19937` seeded from `random_device`.
- Reflection: component factory switch in `ObjectFactory.cpp` (no registry).

## Approach

### 1. Agent transport and session (AF-001, AF-003, AF-013, AF-100)

New `engine/source/engine/agent/` module:

- `AgentServer`: owns a reader thread on stdin, a request queue drained once per
  frame, and a writer that emits one JSON object per line. jsoncpp for parse and
  serialization.
- `ToolRegistry`: name, schema, tier, handler; `tools.list` generated from it.
- `CommandBus`: validates, dedupes by `idempotency_key`, executes on the main
  thread, appends to an in-memory journal, returns a uniform result/error.
- `ErrorCatalog`: static `{code, hint, doc}` table; `MakeError()` is the only way
  to build failures.
- CLI: `--agent` parsed in `Main.h` before `Engine::Init`; `--agent-exit-after`
  optional for tests.

Permissions v1: read/mutate tiers; destructive reserved (no tool uses it yet).

### 2. Deterministic clock (AF-005, AF-006, AF-008)

- Add `Engine::SetFixedTimestep(dt)` and an accumulator in `Run`; agent mode
  starts paused with fixed `dt = 1/60`.
- `time.step {frames, dt?}` runs N iterations synchronously, bypassing wall-clock
  sleep and ImGui frame-rate limiting.
- Replace global RNG use in simulation paths with `RngService` named streams
  (`world`, `fx`), seedable and serializable.

### 3. Canonical order and world hash (AF-085, AF-033, AF-021, AF-022)

- Add `GameWorld::CanonicalEntityView()` returning entities sorted by ID
  (copy of `EntityView()` then `std::sort`); hashing/serialization must use it.
- Make `EntityManager` IDs monotonic across `RemoveAll` (remove the counter
  reset) so references stay valid for the session; persistence in AF-093 later.
- `ComponentSchemaRegistry`: register components with field accessors/validators;
  back the registry with the existing `ObjectFactory` metadata where possible,
  otherwise a table macro per component. Emit from `schema.components`.
- `WorldHasher`: FNV-1a/SHA-less 64-bit over sorted entity IDs, component masks
  and selected scalar/vector component values (transform, name, light params);
  version the algorithm in the reply.

### 4. Snapshot and patch (AF-027, AF-023)

- Reuse `MainObjectFactory` scene JSON for the first snapshot format; add a
  `schema_version` and a `world_hash`.
- `scene.patch`: JSON-Pointer-like paths (`/entities/<id>/Transform3DCom/pos`)
  with type checks against the registry; stage changes, validate all, then
  apply atomically under the command bus.
- `scene.snapshot` sorts entities by ID and components by type name.

### 5. Capture and compare (AF-064, AF-065, AF-048, AF-049)

- `camera.set`: position/target/fov on the active camera.
- `frame.capture`: read the default framebuffer with `glReadPixels`, write PNG
  via a small stb-style encoder already available in SOIL2, path allowlisted to
  the sample bin/asset working dir or `--capture-root`.
- `frame.compare`: decode two PNGs (SOIL2), compute percentage of pixels above
  per-channel tolerance and bounding box; optional heatmap PNG.

### 6. Observability (AF-010, AF-011)

- Ring-buffer sink on the existing spdlog loggers: `{seq, time, level, message}`.
- `log.query`: filters + `since` cursor + limit.
- `metrics.snapshot`: fps, frame ms (last/avg), entity count, allocated bytes.

## Files

| Area | Files |
|---|---|
| New agent module | `engine/source/engine/agent/{AgentServer,ToolRegistry,CommandBus,ErrorCatalog,WorldHasher,JsonUtil}.{h,cpp}` |
| Loop/CLI | `engine/source/engine/Main.h`, `engine/source/engine/Engine.{h,cpp}` |
| ECS determinism | `engine/source/engine/ecs/GameWorld.{h,cpp}`, `ecs/EntityManager.h` |
| Registry | `engine/source/engine/registry/ComponentSchemaRegistry.{h,cpp}` (new) |
| RNG | `engine/source/engine/core/utility/Random.h` (+ `RngService`) |
| Capture | `engine/source/engine/agent/FrameCapture.{h,cpp}` |
| Tests | `tests/agent/{handshake,step,hash,snapshot,capture}.sh` + `scripts/test-agent.sh` |
| Build | `samples/demo/premake-linux.lua` (add sources are globbed already), docs |

## Phases

1. **P1 transport** (AF-001/003/013/100): handshake, tools.list, error catalog,
   command bus, `--agent` loop hook. Test: pipe handshake.
2. **P2 determinism** (AF-005/006/008/085/033/021): fixed clock, step, named RNG,
   canonical order, hash. Test: two-process hash equality.
3. **P3 authoring** (AF-022/023/027): registry, snapshot, atomic patch.
4. **P4 proof** (AF-064/065/048/049): camera, capture, compare.
5. **P5 observability** (AF-010/011): log cursor, metrics.

## Risks and mitigations

- **Determinism across threads**: v1 hashes only sorted IDs + masks + selected
  scalar fields, not floating-point sim results; simulation determinism (AF-052)
  stays out of Wave 1.
- **ImGui/render coupling in agent mode**: keep the window; hook the step before
  `Render()` and skip the sleep. Headless (null renderer) deferred.
- **MSVC regressions**: new code is standard C++20; Windows path only adds the
  same sources. Keep Windows build untouched otherwise.
- **Registry breadth**: start with components used by the demo scene
  (Transform3D, Mesh, Material, Light, camera) and grow by macro registration.

## Verification strategy

- `scripts/test-agent.sh` builds, launches `Demo --agent` with a scripted
  request file, and asserts JSON replies (handshake, step, hash equality,
  snapshot round-trip, capture file exists, error code on bad patch).
- Keep `scripts/test-linux.sh` as the liveness gate; agent tests are correctness.
- Every new tool gets a contract test; `tools.selftest` reports coverage (AF-062).
