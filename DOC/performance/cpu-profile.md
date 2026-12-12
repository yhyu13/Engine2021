# CPU Profile: Editor vs Runtime

Status: measured on 2026-12-12, branch `feature/linux-port`.
Companion spec: `specs/002-cpu-perf/`.
One-page visual: `specs/002-cpu-perf/architecture.html`.

## Conclusion

The demo scene is CPU-bound in a narrow band of work, and the same ten functions
dominate both editor and game mode. Ranked by measured self time across
1,500 stepped frames:

1. **Per-pass scene traversal.** `Scene3DComSys::RenderOpaqueObj` runs ~17 times
   per frame (25,499 calls / 1,500 frames), because the shadow pass re-traverses
   the opaque list once per shadow-casting light and the scene pass traverses it
   again. Every traversal repeats component lookups and frustum culling for the
   same objects.
2. **Frustum culling** costs 140 µs/frame in editor (9.7% of sampled CPU) and
   153 µs/frame in game (10.2%): 803 `AABB::VFCTest` and 3,519
   `Plane::Distance` calls per frame.
3. **Transform rebuilds** cost 187 µs/frame editor (12.9%) and 206 µs/frame game
   (13.7%): `SetRotation` 1,350/frame, `SetScale` 1,350/frame,
   `ToTransformMatrix` 963/frame.
4. **ECS lookups plus atomic guards** cost 147 µs/frame editor (10.1%) and
   153 µs/frame game (10.2%), with ~24,600 component lookups and guard calls per
   frame.
5. **The shadow pass itself** is 607 µs/frame editor and 598 µs/frame game
   (42% / 40% of sampled CPU). This is a scope, not a leaf: it contains the
   culling and draw submission already listed above.

Two always-on code changes were landed from this profile: an in-place particle
depth sort and a sleep-based frame limiter. A third idea, retaining render-batch
vector capacity, measured as a regression and was reverted.

## How the measurement works

- Build configuration `Profile`: `optimize "Speed"`, `symbols "On"`, `-pg`,
  AVX2, `-frandom-seed=longmarch2026`. Defined in `samples/demo/premake-linux.lua`.
- `--profile` calls `moncontrol(0)` before `Engine::Init()` and `moncontrol(1)`
  after it, so asset loading is excluded from the samples.
- The workload is the agent loop: `time.step {frames: 1500}` then `engine.quit`.
  `AgentServer::ExitNow()` runs `_mcleanup()` before `_Exit(0)` so `gmon.out`
  is flushed.
- Stepped frames disable the frame limiter and swap-buffer presentation
  (`FramerateController::SetFrameLimiterEnabled(false)`,
  `Window::SetSkipPresent(true)`), then restore both afterward. Without this,
  vsync alone made 1,500 frames take 0.2–1 s each instead of ~7 ms.
- Editor vs runtime is `samples/demo/bin/Profile/engine-config.json`:
  `"Startup-mode": 0` (editor) or `1` (game), 1920×1080.
- `gprof` samples at 0.01 s. A ~2.2 s run has roughly 220 samples, so one sample
  is 0.45% and differences below ~1 percentage point are noise.
- Machine: 48 cores, GCC 13.1.0. `perf` and `valgrind` were unavailable
  (`kernel.perf_event_paranoid = 3`, `ptrace_scope = 1`), so gprof is the only
  sampler.

Reproduce:

```bash
# build
make -j12 config=profile            # samples/demo/bin/Profile/Demo

# editor run (Startup-mode 0), then
printf '%s\n' \
  '{"jsonrpc":"2.0","id":1,"method":"session.handshake"}' \
  '{"jsonrpc":"2.0","id":2,"method":"time.step","params":{"frames":1500}}' \
  '{"jsonrpc":"2.0","id":3,"method":"engine.quit"}' \
  | samples/demo/bin/Profile/Demo --agent --profile

# report
gprof -b -p samples/demo/bin/Profile/Demo samples/demo/bin/Profile/gmon.out \
  > /tmp/gprof-editor.txt
scripts/profile-summary.py --frames 1500 --top 10 /tmp/gprof-editor.txt
```

Switch `Startup-mode` to `1`, rerun, and save a second profile for the runtime
numbers. Always copy `gmon.out` aside per run; it is overwritten.

## Editor top 10 (self time)

2.17 s sampled over 1,500 frames = **1.45 ms CPU per frame**.
`calls/frame` = calls ÷ 1,500.

| # | Function | Self % | µs/call | calls/frame | Bucket |
|---|---|---|---|---|---|
| 1 | `AABB::VFCTest` | 5.07 | 0.09 | 803 | Culling |
| 2 | `Geommath::Plane::Distance` | 3.69 | 0.02 | 3,519 | Culling |
| 3 | `Renderer3D::BeginShadowing` | 3.23 | 46.67 | 1 | Shadow (607.5 µs/frame total) |
| 4 | `Geommath::SetRotation` | 3.23 | 0.03 | 1,350 | Transforms |
| 5 | `atomic_flag_guard_cond` | 1.84 | 0.00 | 8,640 | ECS guard |
| 6 | `atomic_flag_guard` | 1.84 | 0.01 | 2,262 | ECS guard |
| 7 | `__tcf_0` | 1.84 | 0.03 | 1,035 | TLS artifact, ignore |
| 8 | `MemoryManager::Allocate` | 1.84 | 0.04 | 711 | Allocation |
| 9 | `Particle3D::UpdateTextureCoordinateInfo` | 1.84 | 0.08 | 334 | Particles |
| 10 | `Geommath::FromAxisRot` | 1.38 | 0.01 | 1,350 | Transforms |

Ties at 1.38%: `SetScale` (1,350/frame), `GetComponent<Body3DCom>` (1,040),
`GetComponent<Scene3DCom>` (985), `ToTransformMatrix` (963),
`GetUniformLocationCached` (443), `Renderer3D::Draw(Scene3DNode)` (367),
`Particle3D::Update` (328), `GetComponent<Transform3DCom>` (289),
`GetRotation` (286), `_BeginRenderBatch` (26), `Scene3DComSys::RenderOpaqueObj`
(17), `introsort` (2).

## Runtime top 10 (self time)

2.26 s sampled over 1,500 frames = **1.51 ms CPU per frame**.

| # | Function | Self % | µs/call | calls/frame | Bucket |
|---|---|---|---|---|---|
| 1 | `Geommath::Plane::Distance` | 4.42 | 0.02 | 3,519 | Culling |
| 2 | `atomic_flag_guard_cond` | 3.98 | 0.01 | 8,638 | ECS guard |
| 3 | `AABB::VFCTest` | 3.98 | 0.07 | 803 | Culling |
| 4 | `Geommath::ToTransformMatrix` | 3.10 | 0.05 | 963 | Transforms |
| 5 | `Allocator::Allocate` | 3.10 | 0.07 | 689 | Allocation |
| 6 | `Geommath::SetRotation` | 2.21 | 0.02 | 1,350 | Transforms |
| 7 | `Renderer3D::Draw(MeshData)` | 2.21 | 0.05 | 656 | Batching |
| 8 | `Particle3D::UpdateTextureCoordinateInfo` | 2.21 | 0.10 | 339 | Particles |
| 9 | `atomic_flag_guard` | 1.77 | 0.01 | 2,262 | ECS guard |
| 10 | `std::__introsort_loop` (particle sort) | 1.77 | 15.55 | ~2 | Particles |

Editor and runtime share six of ten entries (frustum tests, plane distance,
rotation, both atomic guards, and particle UV updates). The differences are allocation
(3.1% vs 1.8%), ImGui (4.4% vs 2.8%), and physics (3.5% vs 1.8%), which matter
more in game mode because the editor viewport adds its own draw and UI work.

## Bucket view

Self time grouped by subsystem. `Other` is unclassified; the shadow row is
`BeginShadowing` self only, so read the callback figure for scope. Buckets
overlap: the shadow callback contains culling and batching.

| Bucket | Editor % | Runtime % | Note |
|---|---|---|---|
| Transforms | 12.89 | 13.69 | TRS rebuild per frame |
| ECS + guards | 10.12 | 10.15 | ~24.6k calls/frame |
| Frustum culling | 9.68 | 10.16 | 4,322 calls/frame |
| Render batching | 7.82 | 5.30 | 1,255 draw-path calls/frame |
| Particles | 6.90 | 8.83 | sort + UV + update |
| Allocation | 2.76 | 5.31 | 711–689 allocs/frame |
| ImGui | 2.76 | 4.41 | editor and runtime UI |
| Physics | 1.84 | 3.53 | `Scene::Solve` |
| Shadow (self) | 3.23 | 0.44 | callback: 607 / 598 µs/frame |
| Frame pacing | 0.00 | 0.00 | limiter disabled while stepping |
| Other | 41.86 | 37.87 | long tail |

## What changed, and what it bought

### 1. Particle depth sort: priority queue → in-place sort

`ParticleSystem3D::SortDepth()` copied every particle into a
`std::priority_queue`, cleared the vector, then copied each element back out.
It now sanitizes non-finite distances and calls `std::sort` descending in place.

| Run | Before | After | Result |
|---|---|---|---|
| Editor, `SortDepth` total | 96.66 µs/call (2,276 calls) | 13.32 µs/call (2,253 calls) | ~7.3× cheaper |
| Runtime, `SortDepth` total | 63.24 µs/call (2,372 calls) | 30.06 µs/call (2,329 calls) | ~2.1× cheaper |

The editor function moved from 7.24% to 0.00% self (the work is now inside
`introsort`, 1.38%). Runtime moved from 4.93% to 1.33% self. This is the only
change in this set whose effect is directly comparable across runs: the workload
is identical, and per-call cost does not depend on frame pacing.

### 2. Frame limiter: spin → sleep

The old `FrameEnd` yielded in a loop and then busy-waited the last fraction of
the frame. With vsync active, swap-buffer already consumed most of the 16.7 ms
budget, so the spin was the final **193 µs/frame** in editor and 100 µs/frame in
runtime (9.54% / 4.93% self). The new path sleeps until 0.3 ms before the
deadline, then yields and busy-waits the last 0.5%. It also returns early when
pacing is disabled, which is why `FrameEnd` reads 0.00% in the stepped profiles.

*Caveat:* stepped runs disable the limiter, so this profile cannot show the
sleep path itself. The 193 µs/frame saving is inferred from the old spin's self
time and must be confirmed interactively: run the demo for 60 s with and without
the change and compare CPU use in `top`. That check is still open (T-215).

### 3. Rejected: retain render-batch vector capacity

Clearing per-vector capacity in `_EndRenderBatch` instead of freeing it measured
as a regression: `_EndRenderBatch` rose from 0.46% to 2.74% in editor and from
1.77% to 8.33% in runtime. The change was reverted; `Renderer3D.cpp` is
unmodified in the working tree. Do not reintroduce it without a measured win.

## Next targets, ranked

Expected savings are estimates from the measured share times a feasible
reduction; they are not yet verified.

| Rank | Target | Measured basis | Proposed change | Est. saving/frame |
|---|---|---|---|---|
| 1 | Shadow pass re-traversal | 607 µs/frame; `RenderOpaqueObj` 17×/frame | Cache per-object culling for the frame; skip shadow updates for static lights; one traversal per light instead of one per pass | 150–300 µs |
| 2 | Culling | 140–153 µs/frame; 4,322 calls | Sphere test before AABB, cache static results, SIMD the plane tests | 60–90 µs |
| 3 | Transform rebuild | 187–206 µs/frame | Dirty-flag cache for static objects; build TRS in one pass; skip quaternion→matrix when unchanged | 90–130 µs |
| 4 | ECS lookups + guards | 147–153 µs/frame; 24.6k calls | Archetype/view iteration instead of per-entity `GetComponent`; drop the global atomic guard where the sim is single-threaded | 60–90 µs |
| 5 | Render batching | 80–113 µs/frame | Cache batch keys; avoid per-draw string lookup; reserve once per frame | 16–35 µs |
| 6 | Particles | 100–133 µs/frame | Compute UV info only when the animation frame changes; sort only visible particles | 30–70 µs |
| 7 | Allocation | 40–80 µs/frame | Per-frame arena for transient draw data | 20–40 µs |
| 8 | ImGui | 40–66 µs/frame | Skip UI render when hidden or unchanged | 12–30 µs |
| 9 | Physics | 27–53 µs/frame | Lower priority; measure after the above | 5–20 µs |

Target 1 is structural: each shadow-casting light repeats the component lookup
and culling work that the scene pass already did. Fixing the traversal removes
work from targets 2–5 at the same time, so it should be done first.

## Limits of this profile

- gprof measures CPU self time, not wall time and not GPU time. A frame that
  sleeps shows no samples; a frame that spins shows samples. Do not read the
  totals as frame latency.
- Inlining moves cost between symbols. `SortDepth` now shows 0.00% self because
  its cost is inside `introsort`. Use `total µs/call` when judging a call chain.
- `__tcf_0` (1.84% editor) is a thread-local destructor registration artifact;
  it is not a real target and is listed only because it appears in the top 10.
- The editor and runtime runs are separate processes; compare ranks and call
  counts, not absolute seconds.
- The pre/post `FrameEnd` comparison is confounded: the pre run had the limiter
  enabled, the post run disabled it. Only `SortDepth` is a clean before/after.
- GPU work, the Windows/Vulkan matrix, and `perf`/`valgrind` counters are out of
  scope.
