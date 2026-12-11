# Council Review 2 — Agent Tooling, Protocol, DX

**Verdict.** Scope: can an agent perceive → act → verify with no human? A good inventory of *engine* capabilities, not yet an agent API. Perception (021/026/033), action (023/028), verification (048/050) are separate features; nothing forces them onto one surface, so one can ship 60% of this catalog and still leave the agent unable to close a loop: patch → step → capture → hash → compare.

## Where perceive-act-verify breaks
- Five mutation channels (001, 002, 003, 012, 019); only 003 is journaled. Verification assumes one write path.
- Determinism (085/086/087) underpins 033/048 but sits in Wave 3. Ordering bug: move it to Wave 1.
- Today's only oracle is `test-linux.sh` (timeout + grep). Expose that verdict as a JSON tool.

## Schema and naming
- 001 and 002 are the same transport twice; MCP *is* JSON-RPC 2.0. Fold one.
- Three versioning stories (020, 003, 080); need one `schema_version`.
- 003/009/100 promise an error object but never specify it: no code enum, no required `hint`/`doc`. Publish one schema, ~20 codes.
- No tool naming. Propose `domain.verb`: `scene.patch`, `frame.capture`.
- Casing drifts; criteria mix checkable (world hash) with not ("engine stays responsive", 091).

## Granularity
100 features, mostly M ≈ <u>1.5–3 dev-years</u> for a small team. Too coarse: 050 bundles CLI, setup, assertions, capture. Too fine: 032, 044, 070, 073.

## Permissions and security
014's tiers are right; the boundary leaks. 019 runs Lua past the bus; 090 limits resources, not capabilities; asset paths lack traversal policy; 037/079/098 touch disk or git outside any grant. Rule: every mutating channel, Lua included, goes through 003 under an 014 grant; file tools get allowlists.

## Protocol
Ship MCP/stdio as the one surface: discovery is the point (`tools/list`; resources = registry, asset DB, logs). Collapse 002 into 001. Add `engine call <tool> --json` over the same protocol so CI needs no MCP client. No HTTP API in v1.

## Missing affordances
- **Idempotency:** no request key; a retried `spawn` duplicates. Add `call_id` dedupe in 004.
- **Pagination:** only logs (010) have a cursor; entity/asset lists and 031's 1k report are unbounded.
- **Backpressure:** 011 pushes 1/s; 018 promises "exactly once" with no buffer bound or dead-subscriber rule.
- **Recovery:** no session resume; 004's journal cursor is the resync point.
- **Concurrency:** 016 (isolated worlds) and 095 (leases) are unreconciled models.

## Scores (0–10 leverage)
| Category | Score | Why |
|---|---|---|
| A Control plane | 7 | right primitives; five write paths, no idempotency |
| B World/scene | 8 | stable IDs + patches + hash |
| C Assets | 6 | GUID/CLI/cache solid; graph dilutes |
| D Verification | 8 | golden frames; blocked on ordering |
| E Render | 7 | capture/camera/stats; Vulkan unverified |
| F Build loop | 7 | bootstrap exists; reproducible builds = research |
| G Safety | 7 | determinism keystone; limits vague |
| H Multi-agent | 4 | leases vs isolation; 098/099 out of scope |

## Ten daily tools
`session.handshake`+`tools.list` (001/002) · `build.capabilities` (013) · `time.step` (005) · `scene.hash`+`scene.snapshot` (027/033) · `component.patch` (023) · `entity.find` (021/026) · `camera.set`+`frame.capture` (064/065) · `log.query`+`metrics.snapshot` (010/011) · `frame.compare` (048/049) · `scenario.run` (050/051). One error schema (009/100) everywhere.

## Cut or rewrite five
- **019 Lua hooks — cut.** Arbitrary frame-boundary code defeats 014.
- **045 placeholder synthesis — rewrite fail-closed.** It hides broken refs 038 catches.
- **098/099 — move to repo tooling.** AGENTS.md already does 099.
- **061 time travel — defer.** 004 replay + 033 hash covers most debugging.
- **002 standalone MCP — merge into 001.**

## Minimal v1 surface
MCP/stdio, three tiers, twelve tools: `session.handshake`, `build.capabilities`, `time.step`, `scene.snapshot`, `scene.hash`, `scene.patch` (atomic, idempotent), `entity.find`, `component.patch`, `camera.set`, `frame.capture`, `log.query`, `metrics.snapshot`, plus the `--json` shim and one error schema. Closes perceive→act→verify unattended. Order: 001/003 → 021/023 → 005 → 065 → 033 → 009.

ROI: <u>8–10 days</u> buys a self-verifying loop; 048/050/056 inherit an oracle, and the first broken shader repays it.

Assumption: "agent" is an external LLM client over stdio, not an in-engine planner — hence 019/098 read as out of scope.
