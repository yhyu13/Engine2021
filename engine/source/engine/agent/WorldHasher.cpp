#include "engine-precompiled-header.h"
#include "WorldHasher.h"

#include "engine/ecs/GameWorld.h"
#include "engine/ecs/components/3d/Transform3DCom.h"

#include <cstdio>
#include <cstring>

namespace longmarch
{
	namespace
	{
		class Fnv1a64
		{
		public:
			void Bytes(const void* data, std::size_t size)
			{
				const auto* p = static_cast<const unsigned char*>(data);
				for (std::size_t i = 0; i < size; ++i)
				{
					m_value ^= static_cast<std::uint64_t>(p[i]);
					m_value *= 1099511628211ull;
				}
			}

			template <class T>
			void Pod(const T& value)
			{
				Bytes(&value, sizeof(T));
			}

			std::uint64_t Value() const { return m_value; }

		private:
			std::uint64_t m_value{ 1469598103934665603ull };
		};

		void HashFloat(Fnv1a64& hasher, float value)
		{
			// Normalise -0.0 to +0.0 so equal geometry hashes equally.
			if (value == 0.0f) value = 0.0f;
			std::uint32_t bits = 0;
			std::memcpy(&bits, &value, sizeof(bits));
			hasher.Pod(bits);
		}
	}

	WorldHasher::Result WorldHasher::HashCurrentWorld()
	{
		Result result;
		GameWorld* world = GameWorld::GetCurrent();
		if (!world)
		{
			return result;
		}

		Fnv1a64 hasher;
		const std::string worldName = world->GetName();
		hasher.Bytes(worldName.data(), worldName.size());

		const auto entities = world->CanonicalEntityView();
		result.entities = entities.size();
		hasher.Pod(result.entities);

		for (const auto& e : entities)
		{
			hasher.Pod(e.m_id);
			hasher.Pod(e.m_type);

			auto typeIndices = world->GetEntityMask(e).GetAllComponentTypeIndex();
			hasher.Pod(typeIndices.size());
			for (auto index : typeIndices)
			{
				hasher.Pod(index);
			}

			if (auto transform = world->GetComponent<Transform3DCom>(e); transform.Valid())
			{
				const Vec3f pos = transform->GetGlobalPos();
				HashFloat(hasher, pos.x);
				HashFloat(hasher, pos.y);
				HashFloat(hasher, pos.z);
			}
		}

		result.hash = hasher.Value();
		return result;
	}

	std::string WorldHasher::ToHex(std::uint64_t value)
	{
		char buffer[32];
		std::snprintf(buffer, sizeof(buffer), "0x%016llx",
		              static_cast<unsigned long long>(value));
		return std::string(buffer);
	}
}
