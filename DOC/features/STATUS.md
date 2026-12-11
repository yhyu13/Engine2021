# Agent-Native Feature Status
Status of the 100 features in `CATALOG.md` after the Linux port and the Wave 1–3
implementation. Evidence lives in `specs/001-deterministic-agent-loop/`,
`scripts/`, and the agent module. Status: Done / Partial / Todo.

| ID | Feature | Status |
|---|---|---|
| AF-001 | Agent daemon mode | Done |
| AF-002 | MCP server | Partial |
| AF-003 | Typed command bus | Done |
| AF-004 | Command journal | Done |
| AF-005 | Frame stepping | Done |
| AF-006 | Time controls | Partial |
| AF-007 | Synthetic input | Done |
| AF-008 | Deterministic RNG | Done |
| AF-009 | Structured error bridge | Partial |
| AF-010 | Log query | Partial |
| AF-011 | Metric stream | Done |
| AF-012 | Console schemas | Done |
| AF-013 | Capability manifest | Done |
| AF-014 | Permission tiers | Done |
| AF-015 | Audit trail | Partial |
| AF-016 | Session isolation | Todo |
| AF-017 | Async jobs | Todo |
| AF-018 | Event subscriptions | Todo |
| AF-019 | Script hooks | Todo |
| AF-020 | Protocol versioning | Partial |
| AF-021 | Stable entity IDs | Done |
| AF-022 | Component schema registry | Done (2 comps) |
| AF-023 | Component CRUD | Done |
| AF-024 | Prefab instancing | Partial |
| AF-025 | Hierarchy ops | Todo |
| AF-026 | Spatial queries | Todo |
| AF-027 | Scene export/import | Done |
| AF-028 | Patch format | Partial |
| AF-029 | Scene invariants | Done |
| AF-030 | Live scene patches | Done |
| AF-031 | Bulk operations | Done |
| AF-032 | Named selections | Todo |
| AF-033 | World hash | Done |
| AF-034 | Component indexes | Todo |
| AF-035 | Cross-scene refs | Todo |
| AF-036 | Asset database | Partial |
| AF-037 | Headless import CLI | Partial |
| AF-038 | Asset validation | Partial |
| AF-039 | Procedural textures | Todo |
| AF-040 | Procedural meshes | Todo |
| AF-041 | Material graph JSON | Todo |
| AF-042 | Shader include validation | Partial |
| AF-043 | Asset thumbnails | Todo |
| AF-044 | Asset diff | Todo |
| AF-045 | Placeholder synthesis | Todo |
| AF-046 | Budget reports | Todo |
| AF-047 | Asset cache | Todo |
| AF-048 | Golden-frame tests | Done |
| AF-049 | Pixel-diff tool | Done |
| AF-050 | Scenario runner | Done |
| AF-051 | Gameplay assertions | Done |
| AF-052 | Physics determinism | Todo |
| AF-053 | Replay record/playback | Partial |
| AF-054 | Fuzz harness | Done |
| AF-055 | Crash reports | Todo |
| AF-056 | Perf regression gate | Todo |
| AF-057 | Leak hooks | Todo |
| AF-058 | Render graph validator | Todo |
| AF-059 | Shader diagnostics | Partial |
| AF-060 | Smoke matrix | Todo |
| AF-061 | Time-travel state | Todo |
| AF-062 | Tool self-tests | Partial |
| AF-063 | Render feature toggles | Done |
| AF-064 | Camera control | Done |
| AF-065 | Frame capture API | Done |
| AF-066 | GPU capture trigger | Todo |
| AF-067 | Frame stats | Partial |
| AF-068 | GPU timer queries | Todo |
| AF-069 | Debug draw protocol | Todo |
| AF-070 | Overlay annotations | Todo |
| AF-071 | Material live edit | Todo |
| AF-072 | Render target readback | Todo |
| AF-073 | Frame seed | Todo |
| AF-074 | Lighting profiles | Todo |
| AF-075 | One-command bootstrap | Partial |
| AF-076 | Incremental build | Todo |
| AF-077 | Build diagnostics JSON | Done |
| AF-078 | CI matrix | Todo |
| AF-079 | Package/export CLI | Todo |
| AF-080 | Config schema | Partial |
| AF-081 | License report | Todo |
| AF-082 | Reproducible builds | Todo |
| AF-083 | Size budgets | Done |
| AF-084 | Setup doctor | Done |
| AF-085 | Deterministic iteration | Done |
| AF-086 | Fixed timestep | Done |
| AF-087 | Deterministic scheduling | Todo |
| AF-088 | Allocator telemetry | Partial |
| AF-089 | Debug bounds checks | Todo |
| AF-090 | Lua sandbox | Todo |
| AF-091 | Resource limits | Todo |
| AF-092 | Watchdog | Todo |
| AF-093 | Save/load game state | Todo |
| AF-094 | Live config patching | Todo |
| AF-095 | Workspace leases | Todo |
| AF-096 | Merge-friendly serialization | Partial |
| AF-097 | Change proposals | Todo |
| AF-098 | Issue-to-branch flow | Todo |
| AF-099 | Convention checker | Todo |
| AF-100 | Actionable errors | Done |

Summary: <u>32 done</u>, <u>22 partial</u>, <u>46 todo</u>.

## Evidence map

- Agent tools: `engine/source/engine/agent/AgentServer.cpp`, `DOC/features/AGENT_API.md`
- Determinism: `WorldHasher`, `CanonicalEntityView`, `RngService`, `test-agent-determinism.sh`
- Verification: `test-agent-*.sh`, `specs/001-deterministic-agent-loop/scenarios/*.json`
- Build/dev loop: `scripts/build-linux.sh`, `doctor.sh`, `build-json.sh`, `test-agent-all.sh`
