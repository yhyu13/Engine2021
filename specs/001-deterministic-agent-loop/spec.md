# Feature Specification: Deterministic Agent Loop

**Feature Branch**: `001-deterministic-agent-loop`

**Created**: 2026-12-12

**Status**: Draft (approved by 3-judge council, see DOC/features/REVIEW.md)

**Input**: Wave 1 of DOC/features/CATALOG.md (AF-001, AF-003, AF-005, AF-006,
AF-008, AF-013, AF-021, AF-022, AF-033, AF-085, AF-100)

## Goal

Make Engine2021 drivable and verifiable by an external software agent over a
single stdio protocol: boot in agent mode, step frames deterministically,
mutate and hash world state, and receive structured errors. No human at the
mouse is required for the loop.

## User Scenarios & Testing

### User Story 1 - Agent handshake and discovery (Priority: P1)

An agent launches `Demo --agent`, completes a JSON-RPC handshake over stdio, and
learns the engine version, build/backends and the tool list with schemas, so it
can call tools without guessing.

**Why this priority**: Without a process-level entry point and a machine-readable
capability list, nothing else is reachable.

**Independent Test**: Pipe a handshake and `tools.list` request into the binary;
assert a valid response containing `schema_version`, engine version, backend and
≥12 tool descriptors with JSON schemas.

**Acceptance Scenarios**:

1. **Given** the binary is built, **When** started with `--agent` and sent
   `{"jsonrpc":"2.0","id":1,"method":"session.handshake"}`, **Then** the reply
   contains protocol/schema version, engine version and capability flags.
2. **Given** a handshake, **When** `tools.list` is called, **Then** every tool
   has name, description, input schema and permission tier.
3. **Given** an unknown method, **When** it is called, **Then** the reply is a
   structured error with a stable code and an actionable hint, and the process
   stays alive.

---

### User Story 2 - Deterministic frame stepping (Priority: P1)

An agent pauses the simulation, advances exactly N frames with a fixed timestep,
and reads the resulting simulation time and frame counter.

**Why this priority**: Reproducibility is the precondition for hashing and
golden images; wall-clock `dt` makes results untestable.

**Independent Test**: Step 10 frames twice from a fresh boot; frame counter,
simulation time and world hash match exactly.

**Acceptance Scenarios**:

1. **Given** agent mode, **When** `time.step {frames: 10, dt: 0.0166667}` is
   called, **Then** exactly 10 update+render frames run and the reply reports
   frame counter and simulation time.
2. **Given** the engine is paused, **When** `time.pause` is called, **Then** the
   frame counter stops advancing until `time.resume` or another step.
3. **Given** two fresh runs with the same seed, **When** each steps 10 frames,
   **Then** their world hashes are identical.

---

### User Story 3 - Canonical, reproducible world state (Priority: P1)

An agent requests a world hash and snapshot that do not depend on hash-map
iteration, thread scheduling or global RNG state.

**Why this priority**: All later verification (golden frames, replay, scenarios)
asserts against this hash.

**Independent Test**: Boot, hash, reboot, hash: equal. Change one component:
hash changes. Same commands in two processes: equal hashes.

**Acceptance Scenarios**:

1. **Given** a loaded scene, **When** `scene.hash` is called twice with no
   intervening mutation, **Then** the same digest is returned.
2. **Given** canonical entity iteration, **When** entities are spawned in
   different hash-map orders, **Then** the hash is unchanged (IDs and component
   masks only).
3. **Given** named RNG stream `world`, **When** reseeded to S and stepped, **Then**
   the same random draws and world hash reproduce.

---

### User Story 4 - Scene snapshot and component patch (Priority: P2)

An agent exports the world to JSON, edits a component through a validated
patch, and re-imports atomically.

**Why this priority**: Authoring without the editor is the core agent use case.

**Independent Test**: Export → patch one transform → import → hash matches an
expected value; an invalid patch leaves the world unchanged.

**Acceptance Scenarios**:

1. **Given** a loaded scene, **When** `scene.snapshot` is called, **Then** the
   JSON contains entities sorted by ID, with component type and values.
2. **Given** a snapshot, **When** `scene.patch` sends a valid component change,
   **Then** the change is visible next frame and the reply includes the new hash.
3. **Given** an invalid path/type, **When** the patch is applied, **Then** it is
   rejected atomically with a structured error and the hash is unchanged.

---

### User Story 5 - Component schema registry (Priority: P2)

An agent lists component types, fields, types, defaults and validators.

**Why this priority**: Tools, validation and serialization all need one schema
source instead of a hardcoded switch.

**Independent Test**: `schema.components` returns the registry; a patch built
from it validates; an unknown field is rejected with the allowed list.

**Acceptance Scenarios**:

1. **Given** agent mode, **When** `schema.components` is called, **Then** every
   registered component has name, field list, field types and defaults.
2. **Given** a registry entry, **When** a component patch uses a wrong type,
   **Then** the error names the field, expected type and received type.

---

### User Story 6 - Frame capture and golden compare (Priority: P2)

An agent sets a camera, captures a frame to PNG, and compares two captures with
a perceptual diff.

**Why this priority**: Closes the visual verification loop after determinism.

**Independent Test**: Fixed camera + fixed seed + step N produces a capture;
two runs give a diff under the configured threshold.

**Acceptance Scenarios**:

1. **Given** a camera pose, **When** `camera.set` and `frame.capture` run,
   **Then** a PNG is written and the reply reports path, size and frame number.
2. **Given** two captures, **When** `frame.compare` runs, **Then** it reports
   percent-changed pixels and writes a heatmap when over threshold.

---

### User Story 7 - Logs, metrics and actionable errors (Priority: P3)

An agent tails structured logs and metric snapshots and receives errors with a
stable code, hint and documentation link.

**Why this priority**: Diagnosis and automation need machine-readable failure
data, not prose in stdout.

**Independent Test**: Trigger a known failure; assert the error object contains
`code`, `hint`, `file`, `line`; query logs since a cursor returns exactly the new
records.

**Acceptance Scenarios**:

1. **Given** a failing shader compile, **When** the error is returned, **Then**
   it includes a stable code and a next-step hint.
2. **Given** a log cursor, **When** `log.query {since: cursor}` runs, **Then** only
   newer records are returned and a new cursor is supplied.

### Edge Cases

- Client connects before the world finishes loading: requests queue until ready
  or return `engine_not_ready` with a retry hint.
- Client disconnects mid-step: the engine finishes the step, then exits cleanly.
- Duplicate request id: the cached response is returned, no duplicate mutation.
- Malformed JSON: structured parse error; the session survives.
- `scene.patch` with a stale hash: rejected with `stale_snapshot`.

## Requirements

### Functional

- **FR-001**: `Demo --agent` starts the engine with a stdio JSON-RPC 2.0 server;
  `--agent-port` is out of scope for v1.
- **FR-002**: Every mutating call flows through one command bus with validation,
  idempotency key and journal record.
- **FR-003**: All replies use one envelope: `jsonrpc`, `id`, and either `result`
  or `error {code, message, hint, file?, line?, doc?}`.
- **FR-004**: `tools.list` and `schema.components` are generated from code, not
  hand-maintained lists.
- **FR-005**: `time.pause`, `time.resume`, `time.step {frames, dt?}` control the
  loop; stepping is exact and synchronous.
- **FR-006**: Canonical iteration: entity iteration for hashing/serialization is
  sorted by entity ID, independent of archetype/hash-map order.
- **FR-007**: Named RNG streams (at least `world`, `fx`) are seedable and
  snapshot-able; `Random` global use in sim paths is replaced.
- **FR-008**: `scene.hash` digests sorted `(entity id, component mask, selected
  component values)`; algorithm and version are reported.
- **FR-009**: `scene.snapshot` / `scene.patch` are atomic; failed patches change
  nothing; snapshots carry a hash for optimistic concurrency.
- **FR-010**: `frame.capture` writes PNG at a caller-specified path under an
  allowlisted root, with frame number and camera metadata.
- **FR-011**: `log.query` supports level/time/entity filters, cursor and limit;
  `metrics.snapshot` reports fps, frame ms, entity count.
- **FR-012**: Permission tiers (read/mutate/destructive) gate tools; destructive
  tools require an explicit grant.

### Non-functional

- **NFR-001**: Two fresh processes running the same scripted commands produce
  equal world hashes on the same machine/build.
- **NFR-002**: A step of 1 frame returns within 100 ms after the previous frame
  completes (excluding GPU hitch), verified by the test harness.
- **NFR-003**: Agent mode must not require editor/ImGui interaction; a window is
  allowed, headless is not required for v1.
- **NFR-004**: No new third-party dependency for JSON (use bundled jsoncpp).
- **NFR-005**: Every error code used by tools is registered in one table with a
  hint and a doc anchor (AF-100).

## Key Entities

- **AgentSession**: id, protocol version, granted tiers, connected state.
- **Command**: name, args, idempotency key, journal seq, result/error.
- **WorldSnapshot**: schema version, world hash, entities sorted by ID.
- **ComponentSchema**: type name, fields (name/type/default/validator).
- **ErrorCode**: stable string, hint, doc anchor.

## Success Criteria

- **SC-001**: A shell script performs handshake → step 10 → hash twice in two
  processes and exits 0 only on equal hashes.
- **SC-002**: `scene.snapshot` → `scene.patch` → `scene.hash` changes the hash by
  exactly the patched field and is atomic on failure.
- **SC-003**: `frame.capture` writes a non-empty PNG whose dimensions match the
  requested viewport; `frame.compare` reports 0% diff for identical inputs.
- **SC-004**: Every tool in `tools.list` has an automated contract test
  (AF-062 seeds this).
