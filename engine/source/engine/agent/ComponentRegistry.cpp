#include "engine-precompiled-header.h"
#include "ComponentRegistry.h"

#include "engine/ecs/GameWorld.h"
#include "engine/ecs/components/3d/Transform3DCom.h"
#include "engine/ecs/components/IDNameCom.h"

namespace longmarch
{
	namespace
	{
		const char* kTransform = "Transform3DCom";
		const char* kName = "IDNameCom";

		Json::Value Vec3ToJson(const Vec3f& v)
		{
			Json::Value a(Json::arrayValue);
			a.append(v.x);
			a.append(v.y);
			a.append(v.z);
			return a;
		}

		bool JsonToVec3(const Json::Value& v, Vec3f& out)
		{
			if (!v.isArray() || v.size() != 3) return false;
			for (Json::ArrayIndex i = 0; i < 3; ++i)
			{
				if (!v[i].isNumeric()) return false;
			}
			out = Vec3f(v[0].asFloat(), v[1].asFloat(), v[2].asFloat());
			return true;
		}

		Json::Value Field(const char* name, const char* type, const Json::Value& def)
		{
			Json::Value f;
			f["name"] = name;
			f["type"] = type;
			f["default"] = def;
			return f;
		}
	}

	Json::Value ComponentRegistry::Schema()
	{
		Json::Value components(Json::arrayValue);

		{
			Json::Value c;
			c["name"] = kTransform;
			c["fields"].append(Field("position", "vec3", Vec3ToJson(Vec3f(0.0f))));
			c["fields"].append(Field("scale", "vec3", Vec3ToJson(Vec3f(1.0f))));
			components.append(c);
		}
		{
			Json::Value c;
			c["name"] = kName;
			c["fields"].append(Field("name", "string", Json::Value("")));
			components.append(c);
		}

		Json::Value result;
		result["schema_version"] = 1;
		result["components"] = components;
		return result;
	}

	bool ComponentRegistry::ParseOps(const Json::Value& ops, LongMarch_Vector<PatchOp>& out,
	                                 std::string& error, std::string& hint)
	{
		if (!ops.isArray())
		{
			error = "ops must be an array";
			hint = "Send {\"ops\":[{\"entity\":<id>,\"component\":\"Transform3DCom\","
			       "\"field\":\"position\",\"value\":[x,y,z]}]}.";
			return false;
		}
		for (const auto& op : ops)
		{
			PatchOp parsed;
			if (!op.isObject() || !op.isMember("value"))
			{
				error = "each op needs a value and either entity/component/field or a path";
				hint = "Send entity/component/field or a JSON pointer like "
				       "\"/entities/4/Transform3DCom/position\".";
				return false;
			}
			if (op.isMember("path") && op["path"].isString())
			{
				std::string path = op["path"].asString();
				if (!path.empty() && path.front() == '/') path.erase(0, 1);
				LongMarch_Vector<std::string> parts;
				std::stringstream ss(path);
				std::string part;
				while (std::getline(ss, part, '/')) parts.push_back(part);
				if (parts.size() != 4 || parts[0] != "entities")
				{
					error = "invalid patch path '" + op["path"].asString() + "'";
					hint = "Use /entities/<id>/<component>/<field>.";
					return false;
				}
				try
				{
					parsed.entityId = static_cast<std::uint32_t>(std::stoul(parts[1]));
				}
				catch (...)
				{
					error = "invalid entity id in patch path";
					hint = "Use a decimal entity id.";
					return false;
				}
				parsed.component = parts[2];
				parsed.field = parts[3];
				parsed.value = op["value"];
			}
			else if (op["entity"].isUInt() && op["component"].isString() && op["field"].isString())
			{
				parsed.entityId = op["entity"].asUInt();
				parsed.component = op["component"].asString();
				parsed.field = op["field"].asString();
				parsed.value = op["value"];
			}
			else
			{
				error = "each op needs entity(uint), component(string), field(string), value";
				hint = "See schema.components for valid component/field names.";
				return false;
			}
			out.push_back(parsed);
		}
		return true;
	}

	bool ComponentRegistry::Validate(GameWorld* world, const PatchOp& op,
	                                 std::string& error, std::string& hint)
	{
		if (!world)
		{
			error = "no world loaded";
			hint = "Wait for the scene to load before patching.";
			return false;
		}
		auto entity = world->GetEntityFromID(op.entityId);
		if (!entity.Valid() || !world->HasEntity(entity))
		{
			error = "unknown entity id " + std::to_string(op.entityId);
			hint = "Use scene.snapshot to list valid entity ids.";
			return false;
		}

		if (op.component == kTransform)
		{
			auto transform = world->GetComponent<Transform3DCom>(entity);
			if (!transform.Valid())
			{
				error = "entity has no Transform3DCom";
				hint = "Pick an entity that lists Transform3DCom in scene.snapshot.";
				return false;
			}
			if (op.field == "position" || op.field == "scale")
			{
				Vec3f tmp;
				if (!JsonToVec3(op.value, tmp))
				{
					error = "field '" + op.field + "' expects [x,y,z] numbers";
					hint = "Send a 3-element numeric array.";
					return false;
				}
				return true;
			}
			error = "unknown field '" + op.field + "' for Transform3DCom";
			hint = "Allowed fields: position, scale.";
			return false;
		}

		if (op.component == kName)
		{
			auto name = world->GetComponent<IDNameCom>(entity);
			if (!name.Valid())
			{
				error = "entity has no IDNameCom";
				hint = "Pick an entity that lists IDNameCom in scene.snapshot.";
				return false;
			}
			if (op.field == "name" && op.value.isString())
			{
				return true;
			}
			error = "field 'name' expects a string";
			hint = "Allowed fields: name (string).";
			return false;
		}

		error = "unknown component '" + op.component + "'";
		hint = "Allowed components: Transform3DCom, IDNameCom.";
		return false;
	}

	void ComponentRegistry::Apply(GameWorld* world, const PatchOp& op)
	{
		auto entity = world->GetEntityFromID(op.entityId);
		if (op.component == kTransform)
		{
			auto transform = world->GetComponent<Transform3DCom>(entity);
			if (op.field == "position")
			{
				Vec3f v;
				JsonToVec3(op.value, v);
				transform->SetGlobalPos(v);
			}
			else if (op.field == "scale")
			{
				Vec3f v;
				JsonToVec3(op.value, v);
				transform->SetGlobalScale(v);
			}
		}
		else if (op.component == kName && op.field == "name")
		{
			auto name = world->GetComponent<IDNameCom>(entity);
			name->SetName(op.value.asString());
		}
	}

	Json::Value ComponentRegistry::SnapshotEntity(GameWorld* world, const Entity& entity)
	{
		Json::Value e;
		e["id"] = Json::Value::UInt(entity.m_id);
		e["type"] = Json::Value::UInt(entity.m_type);

		Json::Value components(Json::objectValue);
		if (auto transform = world->GetComponent<Transform3DCom>(entity); transform.Valid())
		{
			Json::Value t;
			t["position"] = Vec3ToJson(transform->GetGlobalPos());
			t["scale"] = Vec3ToJson(transform->GetGlobalScale());
			components[kTransform] = t;
		}
		if (auto name = world->GetComponent<IDNameCom>(entity); name.Valid())
		{
			Json::Value n;
			n["name"] = name->GetName();
			components[kName] = n;
		}
		e["components"] = components;
		return e;
	}
}
