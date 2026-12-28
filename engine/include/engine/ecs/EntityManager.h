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

		//a. Clears entity's live flag straight
		void KillEntity(Entity);

		//b. Does the structural work of entity deletion to circumvent mid-iteration entity removal
		void RecycleEntity(Entity);	

		bool IsEntityLive(Entity) const;
		const Signature& GetEntSignature(Entity) const;
		void SetSignature(Entity, Signature);

	private:
		std::queue<Entity> m_AvailableEntities;
		std::vector<Signature> m_EntSignatures;
		std::vector<bool> m_LiveEntities;

		std::uint32_t m_EntityCnt = 0;
	};

}
