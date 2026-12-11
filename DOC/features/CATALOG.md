# Agent-Native Game Engine: 100-Feature Catalog

Definition used here: an *agent-native* engine lets a software agent perceive world
state, act through typed tools, and verify outcomes deterministically without a human
at the mouse. Every feature below is scoped to be implementable inside Engine2021
(OpenGL/Vulkan C++20 engine, premake builds, ECS + Lua + ImGui).

ID format: `AF-nnn`. Complexity: S (1–2 days), M (3–5 days), L (1–2 weeks).
Acceptance criteria are written so an agent can prove completion with a command,
a file, or a JSON assertion.

## A. Agent control plane (AF-001 – AF-020)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-001 | Agent daemon mode | `Demo --agent` boots headless or windowed and speaks JSON-RPC 2.0 over stdio | `--agent` handshake returns engine version + session id | M |
| AF-002 | MCP server | Expose engine tools (scene, input, capture, tests) over Model Context Protocol | MCP `tools/list` returns ≥20 tools; one call mutates a test scene | M |
| AF-003 | Typed command bus | All mutations go through versioned commands with JSON schemas | Unknown/invalid command returns structured error, no state change | M |
| AF-004 | Command journal | Append-only log of commands + results + timestamps | Journal replays to identical world hash | M |
| AF-005 | Frame-stepped execution | Pause, step N frames, run until predicate | `step 1` advances exactly one frame; predicate run returns match | S |
| AF-006 | Time controls | Pause, scale, fixed dt, single-step simulation | API set/get round-trips; fixed dt reproducible | S |
| AF-007 | Synthetic input | Inject key/mouse/gamepad events by device+code+duration | Injected key triggers bound action; events visible in log | S |
| AF-008 | Deterministic RNG | Named RNG streams seeded per world/entity | Same seed + commands => same world hash | M |
| AF-009 | Structured error bridge | Exceptions/asserts become JSON with code, file, line, hint | Triggered assert yields error object, process survives in agent mode | M |
| AF-010 | Log query API | JSON logs with level/time/entity filters and tailing cursor | Query returns last N matching records since cursor | S |
| AF-011 | Metric stream | FPS, frame time, CPU/GPU ms, entity count over RPC | Snapshot returns typed metrics; stream pushes each second | S |
| AF-012 | Console with schemas | Every console command has args schema + help + examples | `help --json` lists commands with schemas | S |
| AF-013 | Capability manifest | Machine-readable list of build config, backends, features, gaps | Manifest matches build (test asserts backend flags) | S |
| AF-014 | Tool permission tiers | read / mutate / destructive tiers with per-session grants | Destructive tool denied without grant; denial is structured | M |
| AF-015 | Audit trail | Who/what/when for every mutating call | Audit query filters by session and time | S |
| AF-016 | Session isolation | Multiple agent sessions with separate worlds/leases | Two sessions mutate different worlds without interference | M |
| AF-017 | Async jobs | Long operations return job id + status/progress/cancel | Import job reports progress and cancels cleanly | M |
| AF-018 | Event subscriptions | Subscribe to engine events with filters and delivery cursor | Scene change event delivered exactly once per subscriber | M |
| AF-019 | Script hooks | Agent-supplied Lua hooks at safe engine lifecycle points | Hook runs at frame end and can veto a command | M |
| AF-020 | Protocol versioning | Versioned RPC, backward-compatible field policy | Old client rejected with actionable version error | S |

## B. World and scene introspection/editing (AF-021 – AF-035)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-021 | Stable entity IDs | IDs never reused; external refs survive save/load | Entity survives save/load; ID stable; deleted IDs never reused | M |
| AF-022 | Component schema registry | Runtime registry: names, fields, types, defaults, validators | Registry dump validates against component reflection | M |
| AF-023 | Component CRUD | Add/remove/get/patch components with validation | Patch invalid field rejected; valid patch visible immediately | S |
| AF-024 | Prefab instancing | Instantiate, override, unpack prefabs | Override survives reload; unpack detaches instance | M |
| AF-025 | Hierarchy ops | Reparent, reorder, attach with transform preservation | World transform preserved when reparenting | S |
| AF-026 | Spatial queries | Raycast, sphere/AABB overlap, nearest K | Query against known test scene matches golden results | M |
| AF-027 | Scene JSON export/import | Whole-world serialization with stable ordering | Round-trip export/import produces identical world hash | M |
| AF-028 | Patch format | RFC6902-style scene patches with paths | Patch applies atomically; failed path changes nothing | M |
| AF-029 | Scene invariants | Declarative assertions (e.g., "every light has a transform") | Violation report lists entity+field+expected | M |
| AF-030 | Live scene patches | Apply patches to a running world without restart | Patch visible next frame; rollback possible | M |
| AF-031 | Bulk operations | Batch spawn/delete/patch with per-item results | 1k entity batch returns partial-failure report | S |
| AF-032 | Named selections | Persistent selection sets usable by tools | Selection referenced by name in later command | S |
| AF-033 | World hash | Deterministic digest of ECS state | Same world => same hash across runs | S |
| AF-034 | Component indexes | Query by component presence without O(N) scans | Query plan shows index use; latency budget met | M |
| AF-035 | Cross-scene refs | Entity/asset references validated across scenes | Broken ref detected with source+target | M |

## C. Asset pipeline and content generation (AF-036 – AF-047)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-036 | Asset database | GUID + path + dependency graph, persisted | Rename asset keeps GUID; dependents still resolve | M |
| AF-037 | Headless import CLI | Import/optimize/reimport without editor | CLI exit code + JSON report per asset | S |
| AF-038 | Asset validation | Missing refs, bad formats, oversize textures | CI fails with machine-readable issue list | M |
| AF-039 | Procedural textures | Noise/gradient/pattern generator with seeds | Same seed => byte-identical texture | S |
| AF-040 | Procedural meshes | Primitives, extrusions, L-systems to mesh | Deterministic mesh hash; normals valid | M |
| AF-041 | Material graph JSON | Author materials as a graph and compile to shader | Graph compiles; invalid graph reports node+port | L |
| AF-042 | Shader include validation | Parse includes, detect cycles/missing files early | Cycle/missing file reported before GPU compile | S |
| AF-043 | Asset thumbnails | Offscreen render previews for meshes/materials | Headless job writes PNG + manifest | M |
| AF-044 | Asset diff | Compare two builds' assets (added/removed/changed) | Diff report lists hashes and sizes | S |
| AF-045 | Placeholder synthesis | Auto-create placeholder for missing assets | Missing texture replaced, warning includes original path | S |
| AF-046 | Budget reports | VRAM/disk/load-time per asset and scene | Report totals match profiler measurement ±5% | M |
| AF-047 | Deterministic asset cache | Content-addressed cache keyed by inputs | Cache hit avoids reimport; corrupt entry self-heals | M |

## D. Simulation, testing, and verification (AF-048 – AF-062)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-048 | Golden-frame tests | Capture frame at scripted time and compare hash | Baseline matched on repeat runs; diff image on failure | M |
| AF-049 | Pixel-diff tool | Perceptual diff with threshold + region masks | Report gives % changed, bbox, heatmap | S |
| AF-050 | Scenario runner | JSON/YAML scenario: setup, commands, assertions, capture | `scenario run` returns PASS/FAIL JSON | L |
| AF-051 | Gameplay assertion DSL | Assert entity/component/metric predicates | Failed assertion includes observed vs expected | M |
| AF-052 | Physics determinism test | Fixed-step simulation compared across runs | 1k steps produce identical state hash | M |
| AF-053 | Replay record/playback | Record commands+inputs, replay deterministically | Replay hash equals live hash | M |
| AF-054 | Fuzz harness | Random scene/asset inputs with crash/timeout detection | 1k fuzz cases produce no crash; repro saved | L |
| AF-055 | Crash reports | Minidump/stack + last commands + repro command | Crash produces report and repro path | M |
| AF-056 | Perf regression gate | Baseline budgets; fail CI on regressions | Gate rejects >10% frame-time regression | M |
| AF-057 | Leak hooks | Track engine allocations per frame/test | Leak report lists allocation site stacks | M |
| AF-058 | Render graph validator | Detect resource hazards, missing bindings, bad formats | Invalid graph rejected with node+resource | M |
| AF-059 | Shader diagnostics API | Structured compile/link errors with line mapping | Error JSON includes stage, line, message | S |
| AF-060 | Smoke matrix | Run headless/GL/VK variants in CI | Matrix summary JSON; failures isolated | M |
| AF-061 | Time-travel state | Ring buffer of world snapshots + scrub | Restore to frame N reproduces hash | L |
| AF-062 | Tool self-tests | Contract tests for every agent tool | `tools selftest` covers ≥90% of registered tools | M |

## E. Rendering control and observability (AF-063 – AF-074)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-063 | Feature toggles | Runtime switch for SSR/SSAO/bloom/AA/shadows | Toggle changes frame hash deterministically | S |
| AF-064 | Camera control | Set pose/FOV/projection; list cameras | Pose round-trip; screenshot matches viewpoint | S |
| AF-065 | Frame capture API | PNG/HDR capture at arbitrary resolution | Capture written + metadata (camera, frame, seed) | S |
| AF-066 | GPU capture trigger | Trigger RenderDoc/PIX capture when available | Capture file produced or structured "unsupported" | M |
| AF-067 | Frame stats | Pass-level CPU timings and draw counts | Stats match profiler within tolerance | M |
| AF-068 | GPU timer queries | Per-pass GPU ms where backend supports | Query returns values; unsupported is explicit | M |
| AF-069 | Debug draw protocol | Agent draws lines/boxes/labels for N frames | Shapes visible in capture and listed via API | S |
| AF-070 | Overlay annotations | Text/shape overlays anchored to world/entity | Overlay appears in screenshot at anchor | S |
| AF-071 | Material live edit | Get/set material params and see result | Param change reflected in next capture | S |
| AF-072 | Render target readback | Read color/depth/ID buffers to CPU | Readback dimensions/format verified | M |
| AF-073 | Frame seed | Seed for stochastic effects, exposed per frame | Same seed => identical stochastic frame | S |
| AF-074 | Lighting profiles | Named environment/lighting presets | Apply profile changes lighting hash deterministically | S |

## F. Build, packaging, and dev loop (AF-075 – AF-084)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-075 | One-command bootstrap | Detect OS, fetch deps, build, smoke test | Fresh checkout to PASS in one command | M |
| AF-076 | Incremental build | Content hashing for sources/assets | No-op build < 5s; changed file rebuilds subset | M |
| AF-077 | Build diagnostics JSON | Compiler errors normalized to JSON | Error includes file, line, col, code, message | S |
| AF-078 | CI matrix | Linux/Windows × Debug/Release × GL | Matrix artifact with per-cell status | M |
| AF-079 | Package/export CLI | Cook assets, strip, package runnable build | Package runs on clean machine; manifest lists contents | L |
| AF-080 | Config schema | Versioned engine-config with validation/migration | Old config migrates and validates | S |
| AF-081 | License report | Dependency licenses from manifests | Report lists every linked dependency + license | S |
| AF-082 | Reproducible builds | Pinned toolchain, deterministic archives | Two clean builds produce identical artifact hash | L |
| AF-083 | Size budgets | Binary/asset size gates | Gate fails when budget exceeded with breakdown | S |
| AF-084 | Setup doctor | Check toolchain/drivers/libs and propose fixes | Doctor output tells exactly what to install | S |

## G. Runtime safety, determinism, performance (AF-085 – AF-094)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-085 | Deterministic iteration | Stable ECS iteration order independent of hash seed | Same seed/commands => same update order | M |
| AF-086 | Fixed timestep | Accumulator loop with max catch-up | Physics hash stable across frame rates | S |
| AF-087 | Deterministic scheduling | Thread-pool work order contract for sim jobs | Parallel and serial runs produce same hash | L |
| AF-088 | Allocator telemetry | Per-pool usage, fragmentation, peaks | Metrics match totals; no per-frame leaks | S |
| AF-089 | Debug bounds checks | Bounds/overflow checks in debug builds | Out-of-range test traps with actionable message | M |
| AF-090 | Lua sandbox | Instruction/time/memory limits for agent scripts | Runaway script terminated with structured error | M |
| AF-091 | Resource limits | Entity/frame-time/VRAM caps with graceful failure | Cap breach reported; engine stays responsive | M |
| AF-092 | Watchdog | Detect stalled frames/loops, dump state | Simulated hang produces report and recovery path | M |
| AF-093 | Save/load game state | Snapshot world + RNG + time | Load restores hash and continues deterministically | M |
| AF-094 | Live config patching | Apply config changes without restart | Change observable next frame; invalid rejected | S |

## H. Multi-agent collaboration and UX (AF-095 – AF-100)

| ID | Feature | What it does | Acceptance criterion | Cplx |
|---|---|---|---|---|
| AF-095 | Workspace leases | Lease entities/assets to a session | Conflicting write from other session denied | M |
| AF-096 | Merge-friendly serialization | Stable key/array ordering, minimal diffs | Two agent edits merge with no reorder noise | M |
| AF-097 | Change proposals | Stage changes, review diff, approve/apply | Proposal shows world diff; apply is atomic | M |
| AF-098 | Issue-to-branch flow | Link task IDs to branches, commits, PRs | PR body auto-links task and test evidence | S |
| AF-099 | Convention checker | Enforce AGENTS.md rules (naming, tests, docs) | Violations reported with file:line and fix hint | S |
| AF-100 | Actionable errors | Every error includes next-step hints and doc link | Error catalog test asserts hints for top 20 errors | S |

## Suggested waves

- Wave 1 (foundation, ~10 features): AF-001, AF-003, AF-005, AF-008, AF-021, AF-027, AF-033, AF-048, AF-075, AF-100.
- Wave 2 (authoring leverage): AF-002, AF-022, AF-023, AF-026, AF-028, AF-031, AF-050, AF-063, AF-065, AF-095.
- Wave 3 (hardening): AF-004, AF-013, AF-014, AF-036, AF-052, AF-056, AF-058, AF-085, AF-090, AF-093.
- Waves 4+ take the remaining IDs in dependency order (control plane -> authoring -> assets -> verification -> packaging -> collaboration).
