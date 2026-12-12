# Agent API (Wave 1)

Engine2021 speaks line-delimited JSON-RPC 2.0 on stdout when started as
`Demo --agent`. Engine logs move to stderr so stdout stays machine-readable.
One JSON object per line; requests may be pipelined. Mutating calls accept an
optional `idempotency_key` and are recorded in the command journal.

`frame.seed` reseeds the `fx` stream as `seed + frame` at the end of every
frame, so stochastic effects repeat for the same step count.

Live config keys are `max_framerate` (15–1000) and `high_precision` (bool);
changes take effect on the next frame.

Slow frames emit `{"method":"engine.watchdog","params":{"frame","frame_ms","threshold_ms"}}`
when the watchdog is enabled. `engine.status` reports `watchdog_count` and
`last_watchdog_ms`.

Fatal frame errors (engine exceptions) are delivered as a notification:
`{"jsonrpc":"2.0","method":"engine.error","params":{"code":"engine_exception","message":"..."}}`
and the process exits 0 instead of trapping. The notification also carries
`report` (JSON with message, frame, recent commands) and `repro` (a runnable
scenario file) paths under `captures/`.

Error objects always contain: `code`, `message`, `hint`, `doc` (plus `file`
and `line` where the engine can supply them).

## Tools

| Tool | Tier | Params | Returns |
|---|---|---|---|
| `session.handshake` | read | `protocol_version?` | protocol/schema version, engine, capabilities |
| `tools.list` | read | – | tool descriptors + input schemas |
| `schema.components` | read | – | component names, fields, types, defaults |
| `scene.hash` | read | – | `hash`, `entities`, `algorithm`, `frame` |
| `scene.save` | mutate | `path` (.json) | `path`, `entities` |
| `scene.load` | destructive | `path` | `loaded`, `deleted`, `missing_prefabs`, `hash` |
| `scene.snapshot` | read | – | id-sorted entities, components, `hash` |
| `scene.patch` | mutate | `ops[]` (`entity`/`component`/`field` or `path`, `value`) | `applied`, `hash` |
| `frame.capture` | mutate | `path` (relative, .png) | `path`, `width`, `height`, `non_black_pixels`, `frame` |
| `capture.gpu` | mutate | `path?` | structured `capture_unsupported` when RenderDoc is absent |
| `frame.read` | mutate | `x`, `y`, `width`, `height` | `average[4]`, `center[4]`, `frame` |
| `frame.compare` | read | `a`, `b`, `tolerance?` | `changed_pixels`, `percent`, `bounding_box` |
| `frame.seed` | mutate | `seed` | `seed`, `active` |
| `rng.seed` | mutate | `stream?`, `seed` | `stream`, `seed` |
| `rng.draw` | mutate | `stream?`, `count?` | `values[]` |
| `camera.set` | mutate | `position`, `target`, `entity?`/`name?` | `entity`, `position`, `target` |
| `log.query` | read | `since` (byte cursor), `limit?`, `contains?` | `lines`, `next_cursor`, `log_size` |
| `engine.capabilities` | read | – | build, backends, hash, gaps |
| `events.subscribe` | mutate | `types[]` | filter list |
| `events.poll` | read | `since`, `types?`, `limit?` | `events[]`, `next_cursor` |
| `events.emit` | mutate | `type`, `data?` | `seq`, `type` |
| `session.use` | mutate | `id`, `isolate_world?` | `session`, `isolated_world` |
| `history.capture` | mutate | `name` | `entities`, `hash` |
| `history.restore` | mutate | `name` | `restored`, `hash`, `expected_hash`, `hash_match` |
| `history.list` | read | – | in-memory snapshots |
| `hook.set` | mutate | `code` | `installed` |
| `hook.clear` | mutate | – | `true` |
| `memory.track` | mutate | `enabled` | `enabled` |
| `memory.sites` | read | `limit?` | allocation sites with stack frames, counts, bytes |
| `memory.check` | mutate | `frames` | `before`, `after`, `delta`, `per_frame` |
| `lua.eval` | mutate | `code`, `limit?` | `result` (number/string/bool/null/stringified) |
| `light.profile` | mutate | `name` (day/dusk/night) | `profile`, `intensity`, `lights` |
| `light.intensity` | mutate | `entity`, `value` | `entity`, `intensity` |
| `render.validate` | read | – | `ok`, `issues[]` (pass/resource/message) |
| `shader.compile` | mutate | `stage`, `source` | `ok`, `log`, `errors[]` (line/message) |
| `material.get` | read | `entity` | per-material kd/alpha/metallic/roughness/emissive |
| `material.graph` | mutate | `entity`, `graph` (`kd`, `alpha`, `metallic`, `roughness`, `emissive`) | `applied` |
| `material.color` | mutate | `entity`, `color` [r,g,b] | `entity`, `color` |
| `render.state` | read | – | feature flags |
| `render.set` | mutate | `feature`, `enabled` | `feature`, `enabled` |
| `input.key` | mutate | `key`, `action` (tap/press/release) | `key`, `action` |
| `input.state` | read | `key` | `pressed`, `triggered` |
| `input.mouse` | mutate | `x`, `y` | `x`, `y` |
| `entity.instantiate` | mutate | `prefab`, `name?`, `placeholder?`, `position?`, `type?`, `add_to_root?` | `entity`, `prefab`, `placeholder`, `position?` |
| `entity.batch` | mutate | `ops[]` (`spawn`/`delete`) | per-item `ok`, `result`/`error`, `applied`, `failed` |
| `overlay.text` | mutate | `text`, `x`, `y`, `scale?`, `color?`, `frames?` | position, frames |
| `overlay.entity` | mutate | `entity`, `text`, `offset?`, `scale?`, `color?`, `frames?` | projected position, frames |
| `overlay.clear` | mutate | – | `true` |
| `debug.lines` | mutate | `lines[]` (`from`,`to`,`color`), `frames?` | `lines`, `frames` |
| `debug.clear` | mutate | – | `true` |
| `scene.bounds` | read | `entity`, `strict?` | position, AABB min/max/radius, `valid`, `issues[]`; strict raises `engine.error` |
| `scene.check_refs` | read | – | `ok`, `checked`, `issues[]` (parent/child missing, duplicates) |
| `debug.orphan` | destructive | `entity` | `orphaned` (test helper that leaves a dangling child ref) |
| `scene.count` | read | `component` | `count`, `indexed`, `query_ms` |
| `scene.find` | read | `component`, `limit?` | `entities[]`, `indexed`, `query_ms` |
| `scene.query` | read | `center`+`radius` or `origin`+`direction`, `max_distance?`, `limit?` | sorted hits, `count` |
| `entity.find_name` | read | `name` | `entity`, `name` |
| `entity.unpack` | mutate | `entity` | `prefab`, `unpacked` |
| `entity.reparent` | mutate | `entity`, `parent` | `entity`, `parent` |
| `entity.info` | read | `entity` | name, parent, children, position |
| `entity.spawn` | mutate | `name?`, `kind?` (empty/3d), `type?`, `position?`, `add_to_root?` | `entity`, `kind`, `name`, `position?` |
| `session.grant` | mutate | `tier` (destructive) | granted tiers |
| `scene.delete` | destructive | `entity`, `mode?` (single/subtree) | `deleted`, `deleted_count` |
| `scene.validate` | read | – | `ok`, `checked`, `issues[]` |
| `selection.set` | mutate | `name`, `entities[]` | selection |
| `selection.add` | mutate | `name`, `entities[]` | selection |
| `selection.clear` | mutate | `name` | `removed` |
| `selection.list` | read | – | named selections |
| `proposal.stage` | mutate | `name?`, `ops[]`, `owner?` | `proposal`, `changes[]` |
| `proposal.list` | read | – | staged proposals |
| `proposal.show` | read | `proposal` | `changes[]` (from/to) |
| `proposal.apply` | mutate | `proposal` | `applied`, `changes`, `hash` |
| `proposal.drop` | mutate | `proposal` | `dropped` |
| `lease.acquire` | mutate | `entities[]`, `owner?` | leased ids + owner |
| `lease.release` | mutate | `entities[]`, `owner?` | released ids + owner |
| `lease.list` | read | – | active leases |
| `config.get` | read | – | `max_framerate`, `target_frame_ms`, `high_precision` |
| `config.set` | mutate | `key` (max_framerate/high_precision), `value` | applied value + target |
| `limits.set` | mutate | `max_entities` (0 disables) | `max_entities` |
| `limits.get` | read | – | `max_entities`, `entities` |
| `watchdog.configure` | mutate | `enabled`, `max_frame_ms` | applied settings |
| `jobs.submit` | mutate | `tool` (asset.hash/asset.list), `params` | `job`, `state` |
| `jobs.status` | read | `job` | `job`, `state`, `result`/`error` |
| `jobs.wait` | read | `job`, `timeout_ms?` | same as status, after waiting |
| `jobs.cancel` | mutate | `job` | `cancel_requested` (best effort) |
| `asset.inspect` | read | `path` | `ok`, meshes/materials/animations/nodes |
| `asset.thumbnail` | mutate | `entity`, `path` (.png) | capture dimensions + manifest path |
| `asset.validate` | read | – | `ok`, `checked`, `issues[]` (missing/empty scene nodes) |
| `asset.stat` | read | `path` | exists, size, extension, FNV hash |
| `asset.list` | read | `dir`, `recursive?`, `limit?` | files with sizes |
| `errors.list` | read | – | stable codes, descriptions, hints, doc anchors |
| `metrics.snapshot` | read | – | `fps`, `frame_ms`, `entities`, `allocated_bytes`, `peak_allocated_bytes`, `pools[]`, `pool_allocations_total`, `pool_live_total`, `draw_calls`, `instance_draws`, `world_updates`, `gpu_frame_ms`, `gpu_timer_ready` |
| `journal.export` | mutate | `path` (.json) | `path`, `entries`, `world_hash` |
| `journal.replay` | mutate | `path` | `replayed`, `skipped`, `hash` (replays patches, inputs and steps) |
| `journal.query` | read | `since` (seq), `limit?` | `entries[]` (with `time`, `owner`), `next_cursor` |
| `engine.status` | read | – | `paused`, `frame`, `sim_time` |
| `time.pause` | mutate | – | `true` |
| `time.resume` | mutate | – | `true` |
| `time.step` | mutate | `frames` (1–10000), `dt?` (0.0001–0.25) | `frames`, `frame`, `sim_time`, `dt` |
| `engine.quit` | destructive | – | `true` |

## Components exposed to patches

- `Transform3DCom`: `position` (vec3), `scale` (vec3)
- `IDNameCom`: `name` (string)

`scene.patch` validates every op before applying any; a failed op returns
`invalid_patch` and leaves the world hash unchanged.

## Notes and limits

- `scene.hash` digests entity ids, types, component masks and Transform3D
  positions in canonical (id-sorted) order (`fnv1a64-ecs-v1`).
- `frame.capture` reads the back buffer before the window swap; the image
  includes the editor UI and is written under the working directory only.
- `time.step` uses the requested `dt` as a frame-time override and re-pauses
  when the step completes.
- Engine singleton types (1 SceneRoot, 10 EditorCamera, 12 PlayerCamera) are
  rejected with `invalid_params`; app-defined singletons (demo: 15 Player)
  remain the caller's responsibility.
- `events.poll` is cursor-based (exactly-once per client cursor); emitted,
  watchdog and error events share one sequence. `events.subscribe` sets the
  default type filter when `types` is omitted.
- `session.use` selects the logical session id used as the default lease/
  proposal owner. With `isolate_world:true`, the current world is snapshotted for
  the outgoing session and the incoming session's snapshot (or a shared
  baseline) is restored, so sessions keep separate world state across switches.
- `history.capture/restore` keep snapshots in memory and restore by matching ids
  (falling back to names), so a same-session restore reproduces the exact world
  hash; savable entities created after the snapshot are removed.
- `hook.set` runs Lua at each frame end in the sandbox; returning false vetoes
  one world mutation (`scene.patch/delete/load`, `entity.*`, `material.color`,
  `light.*`) with `vetoed`. Hook runs also emit `hook.frame_end` events.
- `memory.track` records allocation call stacks (addresses) per site; `memory.sites`
  returns the top sites by bytes. `memory.check` reports growth.
- `metrics.snapshot` includes per-pool block size, allocations, frees, live,
  peak-live and a fragmentation ratio, plus global peak managed bytes.
- `memory.check` steps frames and reports managed-memory growth; it detects
  trend-level leaks but does not capture allocation stacks.
- `lua.eval` runs Lua in a fresh state with base/math/string/table only and an
  instruction limit (default 100k); os/io/package are unavailable.
- `light.profile` scales every LightCom attenuation.w (day 1.0, dusk 0.5,
  night 0.15); `light.intensity` sets one light. The change is visible on the
  next rendered frame.
- `shader.compile` compiles GLSL in the live context and parses driver logs
  into line/message entries.
- `render.validate` checks mutually exclusive AA modes, wireframe+TAA, and
  shadows without lights; it validates configuration, not a pass graph.
- `material.graph` accepts a node list (`id`, `param`, `value`) with validated
  edges; invalid nodes/edges report the node id and port. It compiles to material
  parameters, not shader source.
- `material.color` sets Material::Kd on every material of an entity's scene
  node; the change is visible on the next rendered frame.
- `capture.gpu` reports `capture_unsupported` unless the process is launched
  under a wired RenderDoc integration; PNG capture remains available.
- `overlay.text` / `overlay.entity` draw text using the ImGui font atlas with a
  dedicated shader before swap; entity labels project through the editor
  camera. Face culling is disabled for the text draw.
- `debug.lines` draws screen-space lines (pixel coordinates) before the window
  swap for N frames; ideal for picking/region annotations.
- `scene.bounds {strict:true}` raises an engine exception on invalid bounds,
  surfacing as an actionable `engine.error`.
- `scene.bounds` reports finite/zero-scale and AABB consistency; invalid bounds
  are returned as issues, not a debug trap.
- `scene.check_refs` validates parent/child references; `scene.load` now purges
  dangling child entries so a reload restores a consistent graph.
- `scene.count`/`scene.find` resolve core component masks and use the archetype
  index (`EntityView(mask)`), reporting `indexed` and elapsed `query_ms`.
- `scene.query` uses entity AABBs when present and transform points otherwise;
  ray hits on point-only entities use `point_threshold` (default 0.5).
- `asset.inspect` loads a mesh with Assimp headlessly and reports counts; the
  `import-asset.py` CLI wraps it with JSON output and an exit code.
- `asset.thumbnail` also suppresses ImGui rendering for the capture frame, so
  the PNG contains the isolated scene node without editor UI.
- `asset.thumbnail` hides other scene nodes, moves the target in front of the
  editor camera for one frame, writes a PNG and a `.manifest.json`, then
  restores the target. The editor UI is still present in the image.
- `asset.validate` checks static/sky renderable types (2, 4, 5, 16 in the
  demo) for missing or empty scene nodes; dynamic type 3 is excluded because the
  demo contains intentional empty dynamic markers.
- Async jobs hash/list on a worker thread; cancellation is best-effort (directory
  listing checks per file, hashing completes).
- `journal.replay` re-applies `scene.patch`, `input.key` and `time.step`
  entries; steps are scheduled through the normal loop, so replay reproduces the
  recorded world hash. Other methods are skipped.
- `input.key` writes InputManager state and marks a one-frame trigger that
  survives the engine's per-frame input copy; systems observe it during the
  next updated frame (verified by F1 -> wireframe).
- `render.set` supports deferred_shading, reverse_z, shadow, fxaa, taa,
  wireframe, bounding_volume.
- `entity.spawn` uses engine `GenerateEntity`/`GenerateEntity3DNoCollision`;
  `type` is the app's EntityType enum (2 is a static object in the demo).
- `scene.delete {selection:"name"}` deletes every entity in the selection and
  clears it; normal delete rules (children, leases, grant) apply.
- `scene.delete` refuses an entity with children unless `mode` is `subtree`;
  subtree deletion removes descendants and detaches the entity from its parent.
- `camera.set` moves the camera transform; orientation follows the editor
  camera controller.
- Known gaps: `engine call` CLI shim, log cursors by record id (currently byte
  offset), Vulkan capture, and audio are not part of Wave 1.

## Example

```bash
printf '%s\n' \
  '{"jsonrpc":"2.0","id":1,"method":"session.handshake"}' \
  '{"jsonrpc":"2.0","id":2,"method":"time.step","params":{"frames":3,"dt":0.0166667}}' \
  '{"jsonrpc":"2.0","id":3,"method":"scene.hash"}' \
  '{"jsonrpc":"2.0","id":4,"method":"engine.quit"}' \
| samples/demo/run-linux.sh --agent
```

Feature status: `STATUS.md` (done/partial/todo for all 100).

Scenarios: `scripts/scenario-run.py <file.json>` runs tools sequentially against
one engine process with assertions, saved results and refs; examples under
`specs/001-deterministic-agent-loop/scenarios/`.

Golden baseline: `scripts/test-agent-golden.sh` (same-machine, 4% threshold).
CLI shim: `scripts/engine-call.sh <tool> '<json>'` boots, runs one tool and exits.
Tests: `scripts/test-agent-all.sh` (contract, two-process determinism,
snapshot/patch atomicity, capture/compare).
