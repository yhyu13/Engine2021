# Agent-Native Feature Status
Status of the 100 features in `CATALOG.md` after the Linux port and the Wave 1–3
implementation. Evidence lives in `specs/001-deterministic-agent-loop/`,
`scripts/`, and the agent module. Status: Done / Partial / Todo.

| ID | Feature | Status |
|---|---|---|
| AF-001 | Agent daemon mode | Done |
| AF-002 | MCP server | Done |
| AF-003 | Typed command bus | Done |
| AF-004 | Command journal | Done |
| AF-005 | Frame stepping | Done |
| AF-006 | Time controls | Done |
| AF-007 | Synthetic input | Done |
| AF-008 | Deterministic RNG | Done |
| AF-009 | Structured error bridge | Done |
| AF-010 | Log query | Done |
| AF-011 | Metric stream | Done |
| AF-012 | Console schemas | Done |
| AF-013 | Capability manifest | Done |
| AF-014 | Permission tiers | Done |
| AF-015 | Audit trail | Done |
| AF-016 | Session isolation | Partial (leases only; no separate worlds) |
| AF-017 | Async jobs | Done |
| AF-018 | Event subscriptions | Done |
| AF-019 | Script hooks | Done |
| AF-020 | Protocol versioning | Done |
| AF-021 | Stable entity IDs | Done |
| AF-022 | Component schema registry | Done |
| AF-023 | Component CRUD | Done |
| AF-024 | Prefab instancing | Done |
| AF-025 | Hierarchy ops | Done |
| AF-026 | Spatial queries | Done |
| AF-027 | Scene export/import | Done |
| AF-028 | Patch format | Done |
| AF-029 | Scene invariants | Done |
| AF-030 | Live scene patches | Done |
| AF-031 | Bulk operations | Done |
| AF-032 | Named selections | Done |
| AF-033 | World hash | Done |
| AF-034 | Component indexes | Done |
| AF-035 | Cross-scene refs | Done |
| AF-036 | Asset database | Done |
| AF-037 | Headless import CLI | Done |
| AF-038 | Asset validation | Done |
| AF-039 | Procedural textures | Done |
| AF-040 | Procedural meshes | Done |
| AF-041 | Material graph JSON | Done |
| AF-042 | Shader include validation | Done |
| AF-043 | Asset thumbnails | Done |
| AF-044 | Asset diff | Done |
| AF-045 | Placeholder synthesis | Done |
| AF-046 | Budget reports | Done |
| AF-047 | Asset cache | Done |
| AF-048 | Golden-frame tests | Done |
| AF-049 | Pixel-diff tool | Done |
| AF-050 | Scenario runner | Done |
| AF-051 | Gameplay assertions | Done |
| AF-052 | Physics determinism | Partial (static step hash; dynamic body crashes manifold map) |
| AF-053 | Replay record/playback | Done |
| AF-054 | Fuzz harness | Done |
| AF-055 | Crash reports | Done |
| AF-056 | Perf regression gate | Done |
| AF-057 | Leak hooks | Done |
| AF-058 | Render graph validator | Done |
| AF-059 | Shader diagnostics | Done |
| AF-060 | Smoke matrix | Partial (Linux GL debug/release; no headless/Vulkan) |
| AF-061 | Time-travel state | Done |
| AF-062 | Tool self-tests | Done |
| AF-063 | Render feature toggles | Done |
| AF-064 | Camera control | Done |
| AF-065 | Frame capture API | Done |
| AF-066 | GPU capture trigger | Done |
| AF-067 | Frame stats | Done |
| AF-068 | GPU timer queries | Done |
| AF-069 | Debug draw protocol | Done |
| AF-070 | Overlay annotations | Done |
| AF-071 | Material live edit | Done |
| AF-072 | Render target readback | Done |
| AF-073 | Frame seed | Done |
| AF-074 | Lighting profiles | Done |
| AF-075 | One-command bootstrap | Done |
| AF-076 | Incremental build | Done |
| AF-077 | Build diagnostics JSON | Done |
| AF-078 | CI matrix | Partial (Linux GL debug/release; no Windows) |
| AF-079 | Package/export CLI | Done |
| AF-080 | Config schema | Done |
| AF-081 | License report | Done |
| AF-082 | Reproducible builds | Done |
| AF-083 | Size budgets | Done |
| AF-084 | Setup doctor | Done |
| AF-085 | Deterministic iteration | Done |
| AF-086 | Fixed timestep | Done |
| AF-087 | Deterministic scheduling | Done |
| AF-088 | Allocator telemetry | Done |
| AF-089 | Debug bounds checks | Done |
| AF-090 | Lua sandbox | Done |
| AF-091 | Resource limits | Done |
| AF-092 | Watchdog | Done |
| AF-093 | Save/load game state | Done |
| AF-094 | Live config patching | Done |
| AF-095 | Workspace leases | Done |
| AF-096 | Merge-friendly serialization | Done |
| AF-097 | Change proposals | Done |
| AF-098 | Issue-to-branch flow | Done |
| AF-099 | Convention checker | Done |
| AF-100 | Actionable errors | Done |

Summary: <u>96 done</u>, <u>4 partial</u>, <u>0 todo</u>.

## Evidence map

- Agent tools: `engine/source/engine/agent/AgentServer.cpp`, `DOC/features/AGENT_API.md`
- Determinism: `WorldHasher`, `CanonicalEntityView`, `RngService`, `test-agent-determinism.sh`
- Verification: `test-agent-*.sh`, `specs/001-deterministic-agent-loop/scenarios/*.json`
- Build/dev loop: `scripts/build-linux.sh`, `doctor.sh`, `build-json.sh`, `test-agent-all.sh`
