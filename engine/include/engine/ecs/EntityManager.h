#pragma once
#include <queue>
#include <vector>
#include "engine/ecs/Types.h"

namespace engine {

	class EntityManager {
	public:
		EntityManager();
		~EntityManager();

		Entity PopEntity();

		// Clears entity's live flag straight
		void KillEntity(Entity);

		// Performs structural work of entity deletion (to circumvent mid-iteration entity removal)
		// Raises the index's generation, so every handle given out before now is stale
		void RecycleEntity(Entity);	

		bool IsEntityLive(Entity) const;
		const Signature& GetEntSignature(Entity) const;
		void SetSignature(Entity, Signature);

	private:
		//True when the handle's generation is the index's current one. Doesn't say whether the entity is live
		bool IsCurrentHandle(Entity) const;

		std::queue<std::uint32_t> m_AvailableIndices;

		//All three are looked up by entity index. Index 0 is reserved, so a default Entity never refers to anything
		std::vector<Signature> m_EntSignatures;
		std::vector<bool> m_LiveEntities;
		std::vector<std::uint32_t> m_Generations;
	};

}
