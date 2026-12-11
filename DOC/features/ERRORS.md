# Agent Error Codes
Every agent API failure returns `code`, `message`, `hint` and `doc`. The live
catalog is available through `errors.list`.
| Code | Meaning | Hint |
|---|---|---|
| `parse_error` | Malformed JSON request | Send one JSON-RPC 2.0 object per line. |
| `method_not_found` | Unknown method | Call tools.list to see the current surface. |
| `not_implemented` | Method reserved but not wired | Call tools.list to see the implemented surface. |
| `invalid_params` | Missing or invalid parameters | Check the tool input_schema. |
| `busy` | Another step/capture is running | Wait for the previous reply before retrying. |
| `engine_not_ready` | No world/window yet | Wait for asset loading to finish. |
| `invalid_patch` | Patch validation failed | Use scene.snapshot to find valid ids/components. |
| `unknown_entity` | Entity id not found | Use scene.snapshot to list entity ids. |
| `unknown_component` | Component type not registered | Use schema.components for valid names. |
| `type_mismatch` | Field value has the wrong type | Match the field type from schema.components. |
| `unknown_field` | Field not on the component | Use schema.components for valid field names. |
| `capture_failed` | Framebuffer capture failed | Step once so a frame is presented, then retry. |
| `capture_unsupported` | Backend has no capture path | Only the OpenGL backend captures frames. |
| `path_not_allowed` | Path escapes the sandbox root | Use a relative .png path under the working directory. |
| `log_unavailable` | Log file missing | Run at least one frame so the log exists. |
| `permission_denied` | Tool tier not granted | Ask the session owner for a higher tool tier. |
| `vetoed` | Frame-end hook vetoed the mutation | Call hook.clear or let the hook return true. |
| `lua_error` | Lua execution failed | Sandbox exposes base/math/string/table with an instruction limit. |
| `protocol_incompatible` | Protocol major version mismatch | Use a client that speaks protocol 0.1. |
| `proposal_not_found` | Unknown proposal id | Use proposal.list to see staged proposals. |
| `lease_conflict` | Entity is leased by another owner | Release the lease or use the owning owner name. |
| `stale_snapshot` | Snapshot hash no longer matches | Take a fresh scene.snapshot before patching. |
| `job_not_found` | Async job id unknown | Submit a new long-running request. |
| `job_cancelled` | Async job was cancelled | Submit a new request. |
| `resource_limit` | Configured limit exceeded | Reduce entities/assets or raise the configured cap. |
| `internal_error` | Unexpected internal failure | Check log.query for the engine error. |

## parse_error

Malformed JSON request. Send one JSON-RPC 2.0 object per line.

## method_not_found

Unknown method. Call tools.list to see the current surface.

## not_implemented

Method reserved but not wired. Call tools.list to see the implemented surface.

## invalid_params

Missing or invalid parameters. Check the tool input_schema.

## busy

Another step/capture is running. Wait for the previous reply before retrying.

## engine_not_ready

No world/window yet. Wait for asset loading to finish.

## invalid_patch

Patch validation failed. Use scene.snapshot to find valid ids/components.

## unknown_entity

Entity id not found. Use scene.snapshot to list entity ids.

## unknown_component

Component type not registered. Use schema.components for valid names.

## type_mismatch

Field value has the wrong type. Match the field type from schema.components.

## unknown_field

Field not on the component. Use schema.components for valid field names.

## capture_failed

Framebuffer capture failed. Step once so a frame is presented, then retry.

## capture_unsupported

Backend has no capture path. Only the OpenGL backend captures frames.

## path_not_allowed

Path escapes the sandbox root. Use a relative .png path under the working directory.

## log_unavailable

Log file missing. Run at least one frame so the log exists.

## permission_denied

Tool tier not granted. Ask the session owner for a higher tool tier.

## stale_snapshot

Snapshot hash no longer matches. Take a fresh scene.snapshot before patching.

## job_not_found

Async job id unknown. Submit a new long-running request.

## job_cancelled

Async job was cancelled. Submit a new request.

## resource_limit

Configured limit exceeded. Reduce entities/assets or raise the configured cap.

## internal_error

Unexpected internal failure. Check log.query for the engine error.


## lease_conflict

Entity is leased by another owner. Release the lease or use the owning owner name.


## proposal_not_found

Unknown proposal id. Use proposal.list to see staged proposals.


## protocol_incompatible

Protocol major version mismatch. Use a client that speaks protocol 0.1.


## lua_error

Lua execution failed. The sandbox exposes base/math/string/table only, with an instruction limit.


## vetoed

A frame-end Lua hook returned false; the next world-mutating command was rejected.

