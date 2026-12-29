#include "engine/ecs/EntityManager.h"

namespace engine {

	EntityManager::EntityManager() {
		m_EntSignatures.reserve(ENTITY_PEAK + 1);
		m_LiveEntities.reserve(ENTITY_PEAK + 1);
		m_Generations.reserve(ENTITY_PEAK + 1);

		m_EntSignatures.emplace_back(Signature{});
		m_LiveEntities.emplace_back(false);
		m_Generations.emplace_back(0);
	};

	EntityManager::~EntityManager() {};

	Entity EntityManager::PopEntity() {
		if (m_AvailableIndices.empty()) { //No recycled index to reuse, so add a new one
			const auto index = static_cast<std::uint32_t>(m_Generations.size());
			m_EntSignatures.push_back(Signature{});
			m_LiveEntities.push_back(true);
			m_Generations.push_back(1);
			return Entity{ index, 1 };
		}

		const std::uint32_t index = m_AvailableIndices.front();
		m_AvailableIndices.pop();
		m_LiveEntities[index] = true;
		return Entity{ index, m_Generations[index] };
	}

	void EntityManager::KillEntity(Entity ent) {
		if (!IsCurrentHandle(ent)) return;
		m_LiveEntities[ent.index] = false;
	}

	void EntityManager::RecycleEntity(Entity ent) {
		//A handle that was already recycled is now stale, so its index can't be freed twice
		if (!IsCurrentHandle(ent)) return;

		m_LiveEntities[ent.index] = false;
		m_EntSignatures[ent.index].reset();
		++m_Generations[ent.index];
		m_AvailableIndices.push(ent.index);
	}

	bool EntityManager::IsEntityLive(Entity ent) const {
		return IsCurrentHandle(ent) && m_LiveEntities[ent.index];
	}

	bool EntityManager::IsCurrentHandle(Entity ent) const {
		return ent.index != 0 && ent.index < m_Generations.size() && m_Generations[ent.index] == ent.gen;
	}

	const Signature& EntityManager::GetEntSignature (Entity ent) const {
		return m_EntSignatures[ent.index];
	}

	void EntityManager::SetSignature(Entity ent, Signature sig) {
		m_EntSignatures[ent.index] = sig;
	}

}
