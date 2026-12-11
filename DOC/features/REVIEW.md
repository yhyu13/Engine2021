# Council Review: 100-Feature Agent-Native Catalog

Three independent judges reviewed `CATALOG.md` against the Engine2021 codebase
(2026-12-12): architecture feasibility, agent API/UX, and verification/ROI.
Full reports: `reviews/judge-1-architecture.md`, `reviews/judge-2-agent-ux.md`,
`reviews/judge-3-verification.md`.

## Verdict

The catalog is a strong capability inventory but not yet an agent API. All three
judges independently identified the same blocker: **determinism is the
foundation**, and its pieces (AF-085 canonical iteration, AF-006 fixed timestep,
AF-008 RNG streams) were scheduled after the features that depend on them.
`scripts/test-linux.sh` proves liveness, not correctness; an engine that hangs
for 45 seconds can still pass.

Scores (0-10):

| Judge | A | B | C | D | E | F | G | H |
|---|---|---|---|---|---|---|---|---|
| 1 Architecture (feasibility) | 5 | 6 | 4 | 4 | 6 | 7 | 3 | 4 |
| 2 Agent UX (leverage) | 7 | 8 | 6 | 8 | 7 | 7 | 7 | 4 |
| 3 Verification (verifiability/ROI) | 9/9 | 8/8 | 7/6 | 7/9 | 7/7 | 8/8 | 6/7 | 6/5 |

## Converged amendments

1. **Reorder around determinism.** Canonical iteration (AF-085), fixed timestep
   (AF-006) and seeded RNG (AF-008) precede hashing (AF-033), snapshots and
   golden frames.
2. **One write path.** AF-001/002/003 collapse into one MCP-compatible JSON-RPC
   surface over stdio with a single command bus, one error schema, and
   idempotency keys. No Lua mutation channel in v1.
3. **One schema source.** AF-022 component registry is a prerequisite for
   tools, validation, serialization and MCP `tools/list`.
4. **Minimal v1 surface (12 tools):** `session.handshake`,
   `build.capabilities`, `time.step`, `scene.snapshot`, `scene.hash`,
   `scene.patch` (atomic, idempotent), `entity.find`, `component.patch`,
   `camera.set`, `frame.capture`, `log.query`, `metrics.snapshot`; plus a
   `engine call <tool> --json` CLI shim and one stable error schema.
5. **Cuts/merges:** AF-002 merges into AF-001; AF-019 (Lua hooks) cut for v1;
   AF-058 cut to a pass-budget validator; AF-087 cut (require serial sim);
   AF-041 merges into AF-071/074; AF-036 merges into AF-047/038; AF-082 merges
   into AF-078/083; AF-045 becomes fail-closed diagnostics; AF-098/099 move to
   repo tooling.
6. **Defer:** AF-061 time travel (replay + hash first), AF-079 packaging,
   AF-060 Vulkan matrix until runtime evidence exists.

## Revised delivery plan

Waves are dependency-ordered; each item lands with an automated acceptance test.

- **Wave 1 — Deterministic agent loop (foundation).**
  AF-001 + AF-003 + AF-013 (handshake/capabilities over stdio, command bus,
  error schema), AF-005 + AF-006 (step/pause/fixed dt), AF-085 (canonical
  iteration order), AF-008 (named RNG streams), AF-033 (world hash),
  AF-021 (durable entity IDs), AF-022 (component registry).
- **Wave 2 — Authoring and proof.**
  AF-023 (component patch), AF-027 (scene snapshot), AF-064 + AF-065
  (camera + frame capture), AF-010 (log query), AF-011 (metrics snapshot),
  AF-048 + AF-049 (golden frame + pixel diff), AF-100 (actionable errors).
- **Wave 3 — Assets and scenarios.**
  AF-037 + AF-038 + AF-047 (import CLI, validation, content cache),
  AF-050 + AF-051 (scenario runner/assertions), AF-031 (bulk ops),
  AF-036 (asset DB, only where AF-047 is insufficient), AF-095 (leases).
- **Wave 4 — Hardening and scale.**
  AF-004 + AF-053 (journal + replay), AF-052 (physics determinism),
  AF-056 (perf gates), AF-090 (Lua sandbox), AF-093 (save/load),
  AF-002 (MCP breadth), remaining IDs in dependency order.

## Biggest risk

Determinism across ECS containers (unordered archetype map, swap-remove storage,
work-stealing `ParEach`), wall-clock `dt`, and a single global RNG. Until a
world hash reproduces across runs, every golden-frame, replay and scenario
feature is unverifiable. Wave 1 exists to remove this risk first.

## ROI

<u>30–32 dev-days</u> (3 engineers, ~2 weeks) covers Wave 1 and half of Wave 2:
an engine that boots in agent mode, steps deterministically, mutates and hashes
a scene, and captures a frame. That loop pays back on the first broken shader or
scene regression, and every later feature inherits the same oracle.
