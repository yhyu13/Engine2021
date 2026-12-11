#pragma once

#include <string>

#include <json/json.h>

#include "engine/ecs/Entity.h"

namespace longmarch
{
	class GameWorld;
	struct EntityDecorator;

	/**
	 * Minimal, hand-registered component schema for agent tools (AF-022).
	 *
	 * v1 covers the components used by the demo scene that can be edited
	 * safely: Transform3DCom (position/scale) and IDNameCom (name). The schema
	 * is the single source for tools.list, scene.snapshot and scene.patch.
	 */
	struct ComponentRegistry
	{
		struct PatchOp
		{
			std::uint32_t entityId{ 0 };
			std::string component;
			std::string field;
			Json::Value value;
		};

		static Json::Value Schema();

		static bool ParseOps(const Json::Value& ops, LongMarch_Vector<PatchOp>& out,
		                     std::string& error, std::string& hint);

		static bool Validate(GameWorld* world, const PatchOp& op,
		                     std::string& error, std::string& hint);

		static void Apply(GameWorld* world, const PatchOp& op);

		static Json::Value SnapshotEntity(GameWorld* world, const Entity& entity);
	};
}
