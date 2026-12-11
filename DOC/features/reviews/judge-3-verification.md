# Judge 3 — Verification and Program Review

## Conclusion

The catalog is directionally right but not executable as written in two weeks. Current evidence is liveness, not correctness: `scripts/test-linux.sh` passes when the Demo runs 45 s and logs `OpenGL Info` (rc 124 is success), so a hung engine also passes. There is no test framework, no CI config, no JSON-RPC layer, and `main()` ignores `argv`; the window is hidden but still needs X11/GLX. About 80 of 100 criteria are checkable by exit code, file, or hash; exceptions are listed below.

## Scores (verifiability / ROI)

| Cat | Score | Basis |
|---|---|---|
| A | 9/9 | Protocol in/out is checkable; unlocks everything; AF-002 breadth is a trap |
| B | 8/8 | Hashes, round-trip, diffs; but presupposes determinism that does not exist |
| C | 7/6 | CLI + hash checks are strong; asset work is secondary now |
| D | 7/9 | Verification is the product; frame/perf gates are environment-bound |
| E | 7/7 | Capture and toggles are cheap proofs; GPU correctness cannot be judged |
| F | 8/8 | Exit codes and artifacts are cleanest; AF-079/082 are low ROI now |
| G | 6/7 | Determinism is a prerequisite, not a feature; parallel ECS blocks it |
| H | 6/5 | Checkable, but worthless before AF-001/003 and live sessions |

## Non-automatable or partial

- **AF-048**: GPU frame hashes are same-machine only; needs tolerance plus AF-049.
- **AF-056**: frame-time gates are flaky without a pinned runner.
- **AF-060**: Vulkan compiles but was never runtime-verified; no headless mode.
- **AF-066 / AF-068**: automation proves a file exists or a value returned, not correctness.
- **AF-079 / AF-082**: need a pinned container; hashes are timestamp/path-sensitive.
- **AF-043**: "headless" thumbnails still need a GL context.
- **AF-092**: "recovery path" is undefined; only detection is automatable.
- **AF-098**: needs network/GitHub; not offline-reproducible.

## Weak or false criteria

- **AF-021** claims IDs are never reused, but `EntityManager::RemoveAll` resets `m_entityID` to 0; "survives save/load" depends on AF-093 (Wave 3).
- **AF-033/004/027** need deterministic iteration; ECS runs through `StealThreadPool`, and AF-085 is Wave 3. Hash sorted IDs or move AF-085 first.
- **AF-048** is Wave 1 but needs camera AF-064 and capture AF-065 (Wave 2).
- **AF-004** cannot replay from commands alone; inputs and RNG must be journaled.
- Undefined: AF-030 rollback depth, AF-034 latency budget, AF-046 profiler basis, AF-050 assertion schema, AF-062 "registered tools" (circular), AF-100 "top 20 errors", AF-002 "a test scene".

## Scope realism

The catalog totals <u>342 dev-days</u> (40 S, 53 M, 7 L) ≈ <u>16 person-months</u>. Its 20-feature/two-week suggestion is ~<u>60 dev-days</u>; a 3-engineer team has ~30. Commit to 13 features (~32 dev-days) with a 2-day buffer.

## Four waves, two weeks (3 engineers)

- **Wave 1 (d1–3):** AF-001, AF-003, AF-033. 033 needs sorted iteration; do it before export.
- **Wave 2 (d3–6):** AF-005, AF-027, AF-064, AF-065. 065 enables visual proof; 064 pins the camera.
- **Wave 3 (d6–8):** AF-006, AF-008, AF-048. 048 after 064/065, same-machine baseline only.
- **Wave 4 (d8–10):** AF-010, AF-013, AF-049. 049 catches what exact hashes miss.

Defer: AF-002 (after 003 + AF-062), AF-004 (needs input capture), AF-021 (ID redesign + AF-093), AF-050 (L, best next slot), AF-060 (needs VK evidence). AF-075 is ~70% met by existing scripts; prove it in a container.

## Best ROI

Week 1: AF-001, 003, 005, 033, 064, 065, 027, 006, 008, 010 — a bootable, steppable, hashable, capture-capable loop.
Week 2: AF-048, 049, 013, 002, 050, 031, 062, 075, 090, 051 — proof, discovery, safety around it.

## Lowest ROI / highest risk

AF-082 (L, no capability gain now); AF-079 (L, nothing to ship); AF-061 (L, needs snapshots and hashes first); AF-087 (L, conflicts with the steal pool — a redesign, not a feature); AF-066 (file-existence evidence only). Watch AF-060 and an early AF-002 as schedule traps.

**ROI:** 3 engineers × 10 days (≈30 dev-days) buys a loop that boots, steps, mutates, hashes, and captures by day 6, then rejects regressions by diff on day 10. It pays back in week 3, when AF-050 turns each remaining criterion into a scenario file.
