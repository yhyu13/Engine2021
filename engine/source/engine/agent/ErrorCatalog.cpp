#include "engine-precompiled-header.h"
#include "ErrorCatalog.h"

#include <map>

namespace longmarch
{
	namespace
	{
		struct Entry
		{
			const char* hint;
			const char* description;
		};

		const std::map<std::string, Entry>& Table()
		{
			static const std::map<std::string, Entry> table = {
				{"parse_error", {"Send one JSON-RPC 2.0 object per line.", "Malformed JSON request"}},
				{"method_not_found", {"Call tools.list to see the current surface.", "Unknown method"}},
				{"not_implemented", {"See tools.list for implemented tools.", "Method reserved but not wired yet"}},
				{"invalid_params", {"Check the tool input_schema.", "Missing or invalid parameters"}},
				{"busy", {"Wait for the previous reply before retrying.", "Another step/capture is running"}},
				{"engine_not_ready", {"Wait for asset loading to finish.", "No world/window yet"}},
				{"invalid_patch", {"Use scene.snapshot to find valid ids/components.", "Patch validation failed"}},
				{"unknown_entity", {"Use scene.snapshot to list entity ids.", "Entity id not found"}},
				{"unknown_component", {"Use schema.components for valid names.", "Component type not registered"}},
				{"type_mismatch", {"Match the field type from schema.components.", "Field value has the wrong type"}},
				{"unknown_field", {"Use schema.components for valid field names.", "Field not on the component"}},
				{"capture_failed", {"Step once so a frame is presented, then retry.", "Framebuffer capture failed"}},
				{"capture_unsupported", {"Only the OpenGL backend captures frames.", "Backend has no capture path"}},
				{"path_not_allowed", {"Use a relative .png path under the working directory.", "Path escapes the sandbox root"}},
				{"log_unavailable", {"Run at least one frame so the log exists.", "Log file missing"}},
				{"permission_denied", {"Ask the session owner for a higher tool tier.", "Tool tier not granted"}},
				{"import_failed", {"Check the file format and dependencies.", "Asset import failed"}},
				{"vetoed", {"Call hook.clear or let the hook return true.", "Frame-end hook vetoed the mutation"}},
				{"lua_error", {"Sandbox exposes base/math/string/table with an instruction limit.", "Lua execution failed"}},
				{"protocol_incompatible", {"Use a client that speaks protocol 0.1.", "Protocol major version mismatch"}},
				{"proposal_not_found", {"Use proposal.list to see staged proposals.", "Unknown proposal id"}},
				{"lease_conflict", {"Release the lease or use the owning owner name.", "Entity is leased by another owner"}},
				{"stale_snapshot", {"Take a fresh scene.snapshot before patching.", "Snapshot hash no longer matches"}},
				{"job_not_found", {"Use metrics.snapshot for engine health.", "Async job id unknown"}},
				{"job_cancelled", {"Submit a new request.", "Async job was cancelled"}},
				{"resource_limit", {"Reduce entities/assets or raise the configured cap.", "Configured limit exceeded"}},
				{"internal_error", {"Check log.query for the engine error.", "Unexpected internal failure"}},
			};
			return table;
		}
	}

	const char* ErrorCatalog::Hint(const std::string& code)
	{
		const auto& table = Table();
		if (auto it = table.find(code); it != table.end()) return it->second.hint;
		return "Check log.query for details.";
	}

	Json::Value ErrorCatalog::Make(const std::string& code, const std::string& message,
	                               const std::string& hint)
	{
		Json::Value error;
		error["code"] = code;
		error["message"] = message;
		error["hint"] = hint.empty() ? Hint(code) : hint;
		error["doc"] = std::string("DOC/features/ERRORS.md#") + code;
		return error;
	}

	Json::Value ErrorCatalog::All()
	{
		Json::Value codes(Json::arrayValue);
		for (const auto& [code, entry] : Table())
		{
			Json::Value e;
			e["code"] = code;
			e["description"] = entry.description;
			e["hint"] = entry.hint;
			e["doc"] = std::string("DOC/features/ERRORS.md#") + code;
			codes.append(e);
		}
		Json::Value result;
		result["codes"] = codes;
		return result;
	}
}
