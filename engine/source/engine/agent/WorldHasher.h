#pragma once

#include <cstdint>
#include <string>

namespace longmarch
{
	/**
	 * Deterministic digest of the current world (AF-033, AF-085).
	 *
	 * Iterates entities in canonical (id-sorted) order and mixes: entity id,
	 * type, sorted component type indices, and the global position of
	 * Transform3DCom when present. The algorithm/version string is reported so
	 * clients can invalidate baselines when the format changes.
	 */
	struct WorldHasher
	{
		struct Result
		{
			std::uint64_t hash{ 0 };
			std::size_t entities{ 0 };
			const char* algorithm{ "fnv1a64-ecs-v1" };
		};

		static Result HashCurrentWorld();
		static std::string ToHex(std::uint64_t value);
	};
}
