# Tasks: Deterministic Agent Loop

Legend: `[P]` can run in parallel with neighbours; `→` hard dependency.
Each task ends with a runnable check; "Done" means the check passed.

## Phase 1 — Transport and control plane

- [x] **T-001** Create `engine/source/engine/agent/` skeleton (`AgentServer`,
  `ToolRegistry`, `CommandBus`, `ErrorCatalog`) and add `--agent` parsing in
  `Main.h`. Done: binary starts, prints one JSON `{"ready":true}` line, exits on
  EOF.
- [x] **T-002** JSON-RPC envelope + request loop on stdin, drained in
  `Engine::PreUpdate`. Done: `session.handshake` returns protocol/schema version
  and engine version.
- [x] **T-003** `ErrorCatalog` with ~20 stable codes and hints; all failures use
  `MakeError`. Done: unknown method returns `method_not_found` with hint; process
  survives. (AF-100) — codes carry hint + doc; full 20-code catalog pending.
- [x] **T-004** `ToolRegistry` with schema generation; `tools.list`. Done: ≥12
  tools with name/description/input schema/tier. (AF-013) — 12 tools registered.
- [x] **T-005** `CommandBus` with idempotency keys, journal sequence, main-thread
  execution. Done: duplicate `idempotency_key` returns cached result; journal seq
  increments once. (AF-003) — idempotency + journal + journal.query landed.
- [x] **T-006** `engine call <tool> --json` CLI shim over the same protocol.
  Done: CI test calls `engine call session.handshake --json` without an MCP client.

## Phase 2 — Determinism (blocks everything else)

- [x] **T-007** Fixed timestep + accumulator in `Engine::Run`; `time.pause`,
  `time.resume`, wall-clock override. Done: paused frame counter does not
  advance; stepped frames use the requested dt. (AF-006) — accumulator/catch-up pending.
- [x] **T-008** `time.step {frames, dt?}` synchronous stepping. Done: one frame
  advances exactly one update+render; reply contains frame/time. (AF-005)
- [x] **T-009** `RngService` with named streams; replace global RNG in sim paths.
  Done: reseed reproduces the same draw sequence. (AF-008)
- [x] **T-010 → T-007** `GameWorld::CanonicalEntityView()` sorted by ID; switch
  hashing/serialization to it. Done: iteration order differs from `EntityView`
  but is stable. (AF-085)
- [ ] **T-011 → T-010** Monotonic entity IDs (no reset on `RemoveAll`). Done:
  deleted ID never reappears in a session. (AF-021)
- [x] **T-012 → T-010, T-009** `WorldHasher` + `scene.hash`. Done: two fresh
  processes produce equal hashes; one component change changes the hash.
  (AF-033)
- [x] **T-013 → T-012** Two-process determinism test `tests/agent/hash.sh`.
  Done: exit 0 only on equal digests. (SC-001)

## Phase 3 — Registry, snapshot, patch

- [x] **T-014 → T-004** `ComponentSchemaRegistry` for demo-scene components;
  `schema.components`. Done: registry lists fields/types/defaults; unknown field
  error names allowed fields. (AF-022)
- [x] **T-015 → T-014, T-010** `scene.snapshot` (sorted, versioned, includes
  hash). Done: snapshot loads back to the same hash for the demo scene. (AF-027)
- [x] **T-016 → T-015** `scene.patch` with type validation and atomic apply.
  Done: valid patch changes exactly one field; invalid patch leaves hash
  unchanged with `invalid_path`/`type_mismatch`. (AF-023)

## Phase 4 — Capture and compare

- [ ] **T-017 → T-008** `camera.set` on the active camera. Done: pose round-trip
  and capture reflects it. (AF-064)
- [ ] **T-018 → T-008** `frame.capture` writing PNG under an allowlisted root.
  Done: non-empty PNG with requested dimensions + metadata. (AF-065)
- [ ] **T-019 → T-018** `frame.compare` pixel diff + heatmap. Done: identical
  images report 0%; one-pixel edit is detected. (AF-048/049)

## Phase 5 — Observability

- [x] **T-020** Log ring buffer + `log.query` with cursor/limit/filters. Done:
  only records after the cursor are returned. (AF-010)
- [x] **T-021** `metrics.snapshot` (fps, frame ms, entity count). Done: values
  match `/proc`-free engine counters within one frame. (AF-011)
- [x] **T-022** `scripts/test-agent.sh` orchestrating T-002..T-021. Done: one
  command returns PASS/FAIL JSON and exits non-zero on any failure.
- [x] **T-023** Document tools in `DOC/features/AGENT_API.md` (generated table
  from `tools.list`) and add to AGENTS.md. Done: docs match live schemas.

- [x] **T-024** Golden-frame baseline script (AF-048): capture once, compare
  later runs with a 4% same-machine threshold. Done:
  `scripts/test-agent-golden.sh` PASS (0.43% drift).
- [x] **T-025** CLI shim: `scripts/engine-call.sh <tool> '<json>'` with
  `--agent-exit-after` support. Done: `test-agent-call.sh` PASS.

- [x] **T-026** JSON scenario runner + assertion DSL (AF-050/051):
  `scripts/scenario-run.py` executes tools in order against one engine process,
  supports saved results, refs, ops (eq/ne/gt/lt/ge/le/contains) and expected
  errors. Scenarios: `specs/001-deterministic-agent-loop/scenarios/*.json`.
  Done: smoke (7 steps) and patch_atomic (6 steps) PASS.

- [x] **T-027** `engine.capabilities` (AF-013): build, backends, hash version,
  known gaps. Done: assets scenario asserts linux + OpenGL.
- [x] **T-028** `scripts/doctor.sh` (AF-084): toolchain, vendors, libs, display,
  binary. Done: DOCTOR PASS.
- [x] **T-029** `scripts/build-json.sh` (AF-077): JSON errors/warnings report.
  Done: BUILD OK report written.
- [x] **T-030** `asset.stat` / `asset.list` (AF-036/038 partial): sandboxed
  stat, FNV hash, directory listing. Done: assets scenario PASS.

- [x] **T-031** `scene.validate` (AF-029): transform finiteness, non-zero
  scale, unique/non-empty names. Done: validate scenario PASS (0 issues,
  negative zero-scale case detected).
- [x] **T-032** `scripts/size-report.py` (AF-083): binary/asset budgets with
  per-type breakdown. Done: 490.3 MB binary, 169.8 MB assets, PASS.

- [x] **T-033** Patch fuzzer (AF-054): `scripts/fuzz-agent.py` mixes valid and
  invalid scene.patch ops in one session, requires structured errors and a valid
  world afterwards. Done: 40 cases (27 applied, 13 rejected), 57 entities valid.
  Shared client: `scripts/agent_client.py`.

- [x] **T-034** Permission tiers + destructive delete (AF-014): `session.grant`
  unlocks `scene.delete`; ungranted deletes return `permission_denied`.
  Done: permissions scenario (4 steps) and delete scenario (57 -> 56) PASS.

- [x] **T-035** Referential integrity on delete (AF-031 partial): `scene.delete`
  rejects entities with children unless `mode:"subtree"`; subtree deletion walks
  descendants and detaches from the parent. Done: cascade scenario PASS
  (57 entities removed, snapshot empty, validate ok).

- [x] **T-036** Entity spawn (AF-024/031 partial): `entity.spawn` creates an
  empty or 3D entity, sets name/position, optionally under SceneRoot. Done:
  spawn scenario creates entity 58, hash changes, validate ok, delete restores 57.

- [x] **T-037** Batch spawn/delete (AF-031): `entity.batch` returns per-item
  ok/result/error with applied/failed counts; deletes still require the
  destructive grant. Done: batch scenario 3 spawns, 1 delete + 1 failure.
  Shared SpawnOp/DeleteOp helpers keep single and batch paths consistent.

- [x] **T-038** Singleton spawn guard (safety): `entity.spawn` rejects engine
  singleton types (1/10/12) in both single and batch paths. Done:
  spawn_singleton scenario gets `invalid_params`, world validates, and the
  engine steps afterwards.

- [x] **T-039** Render feature toggles (AF-063): `render.state` / `render.set`
  for deferred, reverse-z, shadow, fxaa, taa, wireframe, bounding volume.
  Done: render scenario PASS; wireframe capture verified visually.
- [x] **T-040** Synthetic input (AF-007): `input.key` marks a one-frame trigger
  in InputManager, surviving the per-frame previous-state copy; cleared after
  the frame. Done: input scenario toggles wireframe via F1 and restores it.

- [x] **T-041** Journal export/replay (AF-004, AF-053 partial): export writes
  schema/hash/entries; replay re-applies scene.patch entries atomically.
  Done: test-replay.py patches, exports, and reproduces the same hash in a
  fresh process.

- [x] **T-042** Prefab instantiation (AF-024 partial): `entity.instantiate`
  attaches a loaded scene node to a new entity with position/type options.
  Done: prefab scenario creates a cube, validates, steps, and deletes it.
  Override persistence and unpack remain open.

- [x] **T-043** Async jobs (AF-017): jobs.submit/status/wait/cancel for
  asset.hash and asset.list on a worker thread. Done: test-jobs.py matches the
  async hash to asset.stat and lists 5 files.

- [x] **T-044** Structured fatal-error bridge (AF-009, AF-055 partial): agent
  mode suppresses the debug trap for EngineException, catches frame errors,
  emits an `engine.error` notification and exits 0 without teardown. Done:
  crash scenario deletes SceneRoot, gets the notification, clean exit.

- [x] **T-045** Stable snapshot serialization (AF-096): entities are sorted by
  id and component keys are deterministic. Done: two fresh boots produce
  byte-identical snapshots (57 entities, 7594 bytes).

- [x] **T-046** Resource limits (AF-091): `limits.set/get` cap entity count;
  spawn, instantiate and batch reject with `resource_limit` when full.
- [x] **T-047** Watchdog (AF-092): `watchdog.configure` reports frames above a
  threshold via an `engine.watchdog` notification and status counters. Done:
  safety scenario enforces the cap and detects a slow frame.

- [x] **T-048** Crash bundle (AF-055): engine.error writes a report
  (message/frame/last commands) and a runnable repro scenario. Done: crash test
  verifies both files and that the repro reproduces the failure.

- [x] **T-049** Live config (AF-094): config.get/set for max_framerate and
  high_precision, validated and applied without restart. Done: config scenario
  changes target frame time and rejects an invalid rate.

- [x] **T-050** Workspace leases (AF-095): lease.acquire/release/list; patch and
  delete enforce ownership with `lease_conflict`. Done: leases scenario blocks a
  foreign write, allows the owner, and frees the lease.

- [x] **T-051** Change proposals (AF-097): stage/list/show/apply/drop with
  from/to diffs and atomic apply. Done: proposals scenario leaves the hash
  unchanged until apply, then changes it; re-apply returns not found.

- [x] **T-052** Convention checker (AF-099): required docs, executable
  shebang scripts, AGENTS entry points, API row count, task count. Done:
  `scripts/convention-check.sh` PASS (51 tasks, 53 tool rows).
- [x] **T-053** Task branch + PR body helpers (AF-098 partial): task id is
  validated against tasks.md; `--dry-run` prints the branch; PR body links the
  task and test commands. No issue-tracker/PR creation yet.

- [x] **T-054** Frame stats (AF-067): renderer draw-call and instance counters
  exposed by metrics.snapshot. Done: stats scenario shows 17 -> 107 draw calls
  after one step, 6 instance draws.

- [x] **T-055** Framebuffer readback (AF-072): frame.read returns average and
  center RGBA for a back-buffer region. Done: readback scenario reads 64x64 and
  rejects an out-of-bounds region.

- [x] **T-056** GPU frame timer (AF-068): GL_TIME_ELAPSED query spans the frame;
  metrics expose gpu_frame_ms/gpu_timer_ready. Done: gpu scenario reports a
  non-zero GPU time (~56 ms on the debug demo scene).
- [x] **T-057** ImGui monitor fallback: BeginFrame repopulates the monitor list
  from GLFW when init saw none; three back-to-back runs pass without the
  NewFrame assertion.

- [x] **T-058** Scene save/load (AF-093): save blessed entities with
  prefab/name/transform; load replaces them (destructive grant required).
  Done: save_load scenario deletes a subtree, reloads 53 entities, count returns
  to 57 and validates. Agent quit now exits without teardown.
- [x] **T-059** ImGui monitor fallback runs after the backend NewFrame so the
  backend cannot wipe it; five consecutive boots pass.

- [ ] **T-060** Overlay annotations (AF-070) reverted: the ImGui foreground
  draw path executed but neither text nor a filled rect appeared in captures,
  so the API was removed rather than shipped invisible. Revisit with the
  editor's ImGui render order in mind.

- [x] **T-061** Fixed-step determinism probe (AF-052 partial): two processes run
  60 steps at 1/60 s and produce the same world hash. The hash covers ECS
  transforms only, and the demo has no moving rigid bodies, so this proves
  step-hash stability rather than active physics simulation. A follow-up
  attempt to spawn a dynamic body crashed phmap's Manifold set during collision
  resolution (`constructed value does not match the lookup key`), so the
  physics-spawn path was reverted instead of shipping a crash.

- [x] **T-062** Placeholder synthesis (AF-045): entity.instantiate with
  `placeholder:true` substitutes the loaded `sphere` node when the requested
  prefab is absent and reports `placeholder:true`. Done: placeholder scenario
  creates two fallbacks, deletes them, and rejects a missing prefab without the
  flag.

- [x] **T-063** Asset diff (AF-044): asset-diff.py compares path/size/FNV with
  identical/added/removed/changed and --fail-on-diff.
- [x] **T-064** Config schema (AF-080): validate-config.py strips engine comments
  and trailing commas, then checks the window keys/types/ranges. Done:
  test-tooling.sh validates the real config and rejects a bad one.

- [x] **T-065** Named selections (AF-032): selection.set/add/clear/list and
  scene.delete by selection. Done: selections scenario deletes two entities,
  returns the count to 55, and rejects an emptied selection.

- [x] **T-066** Asset cache (AF-047): asset-cache.py reuses manifest entries on
  size+mtime match, rewrites atomically, and rebuilds a corrupt manifest.
  Done: tooling test shows 2 misses, then 2 hits, then 1 update.

- [x] **T-067** Per-frame seed (AF-073): frame.seed reseeds `fx` with seed+frame
  each step. Done: two processes with seed 7 and 2 steps draw identical fx
  values.

- [x] **T-068** Runtime asset validation (AF-038): asset.validate reports
  entities of renderable types whose Scene3DCom has no/empty scene node.
  Done: asset_validate scenario flags an empty spawned 3D entity and passes
  again after deletion.

- [x] **T-069** Package/export CLI (AF-079): package.sh stages the binary,
  assets, config, assimp/minizip libs and a run.sh, then tars it. Done:
  test-package.sh extracts outside the repo and the packaged app answers a
  handshake, hashes 57 entities and quits cleanly.

- [x] **T-070** License report (AF-081): license-report.py scans 17 known
  dependencies for LICENSE/COPYING files, flags missing ones, supports --json
  and --strict. Done: 13 found, 4 missing (Lua540, Remotery, FMOD, minizip).

- [x] **T-071** Incremental build check (AF-076): no-op build is 1s; touching
  AgentServer.cpp rebuilds that unit and relinks in 47s; the next no-op is 1s.

- [x] **T-072** Journal timestamps/owner (AF-015): entries carry epoch time and
  an owner when supplied; query/export include them.
- [x] **T-073** Protocol version check (AF-020): handshake rejects a different
  major version with `protocol_incompatible`.
- [x] **T-074** JSON-pointer patch ops (AF-028): scene.patch accepts
  `/entities/<id>/<component>/<field>` paths.
- [x] **T-075** One-command bootstrap (AF-075): bootstrap.sh runs setup, build,
  doctor; `--test` adds the agent contract test. Done: BOOTSTRAP PASS.

- [x] **T-076** Deterministic scheduling (AF-087): agent mode runs GameWorld
  updates serially and skips MultiThreadJoin; capabilities report
  deterministic_scheduling. Done: scheduling scenario and two-process hash
  determinism pass.

- [x] **T-077** Hierarchy ops (AF-025): entity.reparent preserves world
  position/scale and rejects cycles; entity.info reports parent/children.
  Done: hierarchy scenario reparents Floor under Sponza, preserves position,
  rejects a cycle, and restores the root.

- [x] **T-078** Spatial queries (AF-026): scene.query supports sphere and ray
  queries with nearest-K sorting, using AABBs when available and transform
  points otherwise. Done: spatial scenario (sphere 57 hits, ray 9 hits, far
  query 0).

- [x] **T-079** Perf regression gate (AF-056): perf-check.py steps 30 frames and
  compares draw_calls (10%), gpu_frame_ms/frame_ms (50% for debug noise) to a
  baseline; --update writes it. Done: baseline run passes; a 1.0 baseline fails.

- [x] **T-080** Debug draw protocol (AF-069): debug.lines draws screen-space
  lines with a runtime shader before swap; debug.clear removes them. Done:
  debug_lines scenario captured a red line at y=540 and read a red-shifted strip.

- [x] **T-081** Budget report (AF-046): budget-report.py reports binary size,
  per-group asset size/counts, and cold-start-to-handshake time. Done: 492.6 MB
  binary, 169.8 MB assets across 303 files, 772 ms cold start.

- [x] **T-082** Procedural textures (AF-039): proc-texture.py writes seeded
  value-noise PNGs; equal seeds are byte-identical, different seeds differ.
  Done: tooling test compares SHA-256 hashes.

- [x] **T-083** Procedural meshes (AF-040 partial): proc-mesh.py writes
  deterministic OBJ for cube/plane/sphere/prism with unit normals. Done:
  tooling test checks equal-argument hashes, sphere/cube difference, normals.
  L-systems are not implemented.

- [x] **T-084** Material live edit (AF-071): material.color sets Kd on all
  materials of an entity's scene node. Done: material scenario changes the floor
  red (27% pixels changed) and restores the original gray.

- [x] **T-085** Lua sandbox (AF-090): lua.eval runs in a fresh state with
  base/math/string/table, no os/io/package, and an instruction limit. Done: lua
  scenario evaluates math/strings, sees os as nil, and terminates an infinite
  loop with lua_error.

- [x] **T-086** Event subscriptions (AF-018): events.emit/subscribe/poll with a
  shared sequence, cursor, type filters, and watchdog recording. Done: events
  scenario filters custom/other, returns zero after the cursor, then sees the
  next event.

- [x] **T-087** Shader include validation (AF-042): validate-shaders.py walks
  includes, resolves relative to the including file, and reports missing files
  and cycles. Done: project shaders pass; temp missing/cycle cases fail.

- [x] **T-088** Component indexes (AF-034): scene.count/find resolve core
  component masks and query the archetype index with timing. Done: components
  scenario counts 57 transforms, returns 3 ids, rejects an unknown component,
  and finds lights.

- [x] **T-089** Release build + smoke (AF-060/AF-078 partial): fixed a missing
  EntityDecorator::GetComponent<Transform3DCom> instantiation that broke the
  release link; test-release.sh builds release and runs handshake/hash/step/quit.
  Done: release binary 10.9 MB, 57 entities, same scene hash as debug.

- [x] **T-090** Lighting profiles (AF-074): light.profile day/dusk/night scales
  all LightCom intensity multipliers; light.intensity edits one. Done: lighting
  scenario darkens the scene by 34% of pixels and restores day.

- [x] **T-091** MCP stdio server (AF-002): mcp-server.py bridges initialize,
  tools/list and tools/call to one agent process. Done: test-mcp.py exposes 77
  tools and calls scene.hash.

- [x] **T-092** GPU capture trigger (AF-066): capture.gpu returns a structured
  capture_unsupported error when RenderDoc is not attached. Done: gpu_capture
  scenario asserts the structured result and a PNG fallback.

- [x] **T-093** Close AF-006/AF-010 against their acceptance criteria:
  time.pause/resume/step plus config max_framerate cover set/get and fixed-dt
  reproducibility; log.query returns filtered records after a byte cursor.
  Accumulator catch-up and record-id cursors remain future refinements.

- [x] **T-094** Memory growth check (AF-057 partial): memory.check steps frames
  and reports before/after/delta/per_frame. Done: three 10-frame checks show
  shrinking deltas (71 KB, 4.7 KB, 1.7 KB); allocation stacks are not captured.

- [x] **T-095** Frame-end script hooks (AF-019): hook.set runs Lua at frame end
  in the sandbox; a false result vetoes one world mutation. Done: hooks scenario
  vetoes a patch with `vetoed`, clears, then applies it, and sees hook events.

- [x] **T-096** Logical session ids (AF-016 partial): session.use sets the
  default owner for leases/proposals; a second session hits lease_conflict on a
  leased entity. Done: sessions scenario switches A/B and verifies the conflict
  and the owner's allowed write. Separate worlds remain unimplemented.

- [x] **T-097** Reference validation (AF-035): scene.check_refs reports missing
  parent/child targets and duplicates; debug.orphan creates a dangling child for
  the negative test; scene.load purges dangling children. Done: refs scenario
  detects the orphan and passes again after reload.

- [ ] **T-098** Reproducible builds (AF-082) probe: two clean release builds
  produced different binaries (`a9e81e15…` vs `8d33d1fd…`). No `__DATE__`/
  `__TIME__` uses were found. Next steps: add `-frandom-seed` and
  `-ffile-prefix-map` to premake, then diff stripped sections to locate the
  nondeterministic input.

- [x] **T-099** Entity thumbnails (AF-043 partial): asset.thumbnail hides other
  scene nodes, places the target in front of the editor camera, captures PNG +
  manifest, and restores. Done: thumbnail scenario writes both files; framing
  and UI isolation are incomplete.

- [x] **T-100** Overlay text (AF-070): overlay.text/entity/clear render using the
  ImGui font atlas and a dedicated shader; entity text projects through the
  camera. Done: overlay scenario shows red AGENT and green YBOT at the anchored
  entity. The earlier failure was face culling, not the draw list.

- [x] **T-101** Reproducible builds (AF-082): adding
  `-frandom-seed=longmarch2026` to engine/app builds made two clean release
  builds byte-identical (`ccd8788d…`). `scripts/test-reproducible.sh` codifies
  the check (about two full release builds).

- [x] **T-102** Render config validation (AF-058 partial): render.validate
  rejects TAA+FXAA, wireframe+TAA, and shadows without lights, reporting
  pass/resource/message.
- [x] **T-103** Material graph (AF-041 partial): material.graph applies `kd`;
  unsupported graphs are rejected. Done: render_validate scenario covers both.

- [x] **T-104** Bounds checks (AF-089 partial): scene.bounds reports finite/
  zero-scale transforms and AABB min<=max issues. Done: bounds scenario flags a
  zero-scale entity and recovers.
- [x] **T-105** History ring (AF-061 partial): scripts/history.py captures,
  lists and restores scene.save snapshots (max 20) through scene.load. Done:
  test-history.py deletes a subtree, restores 57 entities and a valid graph.
  Entity ids change, so hashes are not reproduced.

- [x] **T-106** Shader diagnostics (AF-059): shader.compile compiles GLSL and
  parses driver logs (both "0:12:" and "0(2):" formats) into line/message
  entries. Done: shader_material scenario compiles valid/invalid stages.
- [x] **T-107** Material parameters (AF-041 partial): material.get and
  material.graph now cover kd/alpha/metallic/roughness/emissive.

- [x] **T-108** Headless import CLI (AF-037): asset.inspect loads meshes via
  Assimp; import-asset.py prints JSON and exits non-zero on failure. Done:
  MaleHuman.obj reports 1 mesh/2 materials; tooling test covers success/failure.

- [x] **T-109** Peak allocator telemetry (AF-088 partial): MemoryManager
  tracks a peak managed-memory high-water mark and metrics exposes
  peak_allocated_bytes. Done: metrics_peak scenario checks it is positive and
  monotonic across a memory check.

- [x] **T-110** Prefab persistence (AF-024): instantiate takes prefab+name;
  entity.find_name locates instances; name/position overrides survive
  scene.save/load; entity.unpack confirms independent copies. Done:
  prefab_persist scenario + test-prefab-persist.py pass.
- [x] **T-111** Issue-to-branch closure (AF-098): task-branch validates task ids
  and creates branches; pr-body links the task and test commands. No tracker API.

- [x] **T-112** Identity-preserving history (AF-061): history.capture stores an
  in-memory doc; restore patches existing entities by id/name and deletes extras.
  Done: history scenario restores the exact hash after a patch and after a spawn.

- [x] **T-113** L-system meshes (AF-040): proc-mesh.py adds a deterministic
  Koch-like ribbon L-system; primitives, prism extrusion, and L-systems now all
  emit OBJ with unit normals. Done: tooling test checks determinism and iteration
  changes.

- [x] **T-114** Per-pool allocator telemetry (AF-088): MemoryManager counts
  allocations/frees per pool with a peak-live high-water mark; metrics exposes
  pools, totals, fragmentation ratio and global peak. Done: metrics_pools
  scenario passes.

- [x] **T-115** UI-free thumbnails (AF-043): ImGuiDriver can close a frame
  without rendering; asset.thumbnail uses it so previews contain only the scene
  node, plus the manifest. Done: thumbnail scenario and visual check.

- [x] **T-116** Asset database (AF-036): asset-db.py assigns content GUIDs and
  parses OBJ/MTL dependencies into GUID edges; a renamed material keeps its GUID
  and the model's dependency resolves to the new path. Done: tooling test.

- [x] **T-117** Tool contract coverage (AF-062): tool-coverage.py lists the live
  registry and counts tool names referenced by scenarios/tests. Missing tools
  were exercised; coverage is 99/99 (100%). Done: gate requires >=90%.

- [x] **T-118** Material node graph (AF-041): material.graph accepts nodes with
  id/param/value and edges; invalid nodes/edges report node and port. Done:
  material_graph scenario applies kd/metallic and rejects bad nodes/edges.
- [x] **T-119** Strict bounds (AF-089): scene.bounds {strict:true} raises an
  engine exception on invalid bounds, delivered as engine.error. Done:
  test-bounds-strict.sh.

- [x] **T-120** Render graph validator (AF-058): validate-render-graph.py checks
  missing producers, duplicate writers and cycles, naming pass and resource.
  Done: tooling test covers a valid chain and an invalid graph.

- [x] **T-121** Full replay (AF-053): journal.replay schedules time.step entries
  through the engine loop and applies input.key events, so patch+input+steps
  reproduce the recorded hash. Done: test-replay-full.py matches `0x4a318954…`.

- [x] **T-122** Allocation site stacks (AF-057): memory.track records backtrace
  sites for allocations; memory.sites lists frames, counts and bytes. Done:
  memory_sites scenario shows sites with frames after a memory check.

- [ ] **T-123** Vulkan backend probe: added the missing VulkanTexture2D cases in
  Texture2D::Create/LoadFromFile. Vulkan now passes texture creation and fails
  during Init reading a JSON (`FileSystem::GetCachedJsonCPP`, jsoncpp rejects a
  commented config) before agent mode enables graceful errors. GL remains the
  verified backend; AF-060/AF-078 stay partial (no Windows/Vulkan rows).

- [x] **T-124** Dynamic physics determinism (AF-052): the contact-pair set was
  replaced with a vector (phmap's Manifold set asserted on emplace), and
  entity.spawn gained a `physics` kind with velocity/mass. Done:
  test-physics-dynamic.py reproduces the moving-body hash across two processes.

- [x] **T-125** Isolated session worlds (AF-016): session.use {isolate_world:true}
  snapshots the outgoing session and restores the incoming session's snapshot
  from a shared baseline. Done: session_worlds scenario keeps positions 1 and 2
  separate across A/B switches.

## Dependencies summary

T-001 → T-002 → {T-003, T-004} → T-005 → T-006
T-007 → T-008 → T-017/T-018
T-007 → T-010 → T-011/T-012 → T-013
T-004 → T-014 → T-015 → T-016
T-008 → T-018 → T-019
{T-005, T-012} → T-022
