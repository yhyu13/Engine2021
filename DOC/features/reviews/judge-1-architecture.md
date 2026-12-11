# Judge 1 — Architecture Review

## Verdict

The premise is achievable, but not in this wave order. Engine2021 has typed components, archetype ECS, per-component JSON and a demo scene save. It lacks reproducible world state, and Wave 1 depends on it. Scores are feasibility, not feature value.

## Feasibility scores

| Category | Score | Basis |
|---|---|---|
| A. Control plane | <u>5 / 10</u> | Protocol work is easy C++; no headless boot or central mutation; `Engine::Run` hardwires window, ImGui and render (`Engine.cpp:189-230`). |
| B. World introspection | <u>6 / 10</u> | Access and ParentCom/ChildrenCom exist. Registry is a hardcoded switch (`ObjectFactory.cpp:81-110`); core save/load throws (`348-368`). |
| C. Assets | <u>4 / 10</u> | Path-keyed assets, no GUID or import CLI; no shader-graph compiler. |
| D. Verification | <u>4 / 10</u> | No test framework; the smoke script only asserts a <u>45-second</u> run; readback limited to `glReadPixels`. |
| E. Rendering | <u>6 / 10</u> | Pass begin/end and SSR/bloom/motion-blur toggles exist; no render graph or GPU timers. |
| F. Build loop | <u>7 / 10</u> | premake plus scripts already cover build and smoke test; CI and packaging are additive. |
| G. Determinism | <u>3 / 10</u> | Weakest category; see risk. |
| H. Collaboration | <u>4 / 10</u> | Multiple worlds exist; `s_currentWorld` is global; no leases. |

## Hidden coupling

- `EntityView` walks an unordered archetype map (`GameWorld.cpp:543-560`) and storage swap-removes; order is unstable.
- Wall-clock `dt`; pause sleeps (`Engine.cpp:207`, `GameWorld.cpp:241`); no accumulator.
- One global `mt19937` from `random_device` (`Random.h:11`, `Engine.cpp:69`); no streams or snapshot.
- Type IDs come from a first-use counter (`BaseComponent.h:102`); masks vary with static-init order.
- IDs are sequential and reset on `RemoveAll` (`EntityManager.h:36`); lookup and destroy are O(N).
- Scene I/O exists only in `MainObjectFactory`; `Window::InitializeWindow` always builds a GL context; `ParEach` work-steals without order.

## Dependency order

Loop extraction (AF-005 + AF-006) → command bus (AF-003) → registry (AF-022) → stable IDs (AF-021) → canonical iteration (AF-085) → world hash (AF-033) → journal (AF-004) → daemon/MCP (AF-001/002) → serialization (AF-027) → capture and golden frames (AF-065/048). Hashing cannot precede registry and canonical order.

## Ten highest-leverage

| # | ID | Why |
|---|---|---|
| 1 | AF-022 | Schema source for tools, serialization, validation and MCP; replaces the hardcoded switch. |
| 2 | AF-003 | One mutation path enables journal, audit, leases and undo. |
| 3 | AF-085 | Precondition for every hash, replay and golden test. |
| 4 | AF-033 | The verification primitive other criteria assert against. |
| 5 | AF-004 | Makes failures reproducible; feeds replay and diff. |
| 6 | AF-001 | The process boundary makes it agent-native; scope windowed. |
| 7 | AF-005 | Frame-step plus fixed dt (merge AF-006). |
| 8 | AF-021 | Durable IDs make references, prefabs and journal entries meaningful. |
| 9 | AF-027 | Generic round-trip is the authoring substrate; promote it into core. |
| 10 | AF-048 | Closes the feedback loop, after 3, 4 and 10. |

## Five to cut or merge

| ID | Action | Reason |
|---|---|---|
| AF-058 | Cut to a pass-budget validator | No render graph exists; `Renderer3D` is hand-ordered. |
| AF-087 | Cut; require serial simulation | Needs a task graph, not work-stealing. |
| AF-041 | Merge into AF-071/074 | Fixed PBR structs; a graph needs shader codegen. |
| AF-036 | Merge into AF-047/038 | Path-model rewrite; hashes and validation suffice. |
| AF-082 | Merge into AF-078/083 | Toolchain pinning is CI ops, not leverage. |

## Wave 1 amendment

Run AF-001 (windowed), AF-003, AF-005+006, AF-008, AF-021, AF-022, AF-033, AF-085, AF-075, AF-100. Move AF-027 to Wave 2 behind AF-022, and AF-048 behind AF-065 and canonical order. Keep AF-008 with AF-085.

## Single biggest technical risk

Determinism. Unordered archetype iteration, swap-remove storage, work-stealing `ParEach`, wall-clock `dt`, one global RNG and GPU raster differences mean "same commands produce the same hash" cannot pass as written. Fixing it touches ECS containers, the frame clock and the render loop. Without it in Wave 1, every verification feature is built on sand.
