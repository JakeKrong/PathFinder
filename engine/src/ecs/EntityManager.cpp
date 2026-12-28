#include "engine/ecs/EntityManager.h"

#include "assert.h"
#include <stdexcept>

namespace engine {

	EntityManager::EntityManager() {
		m_EntSignatures.reserve(ENTITY_PEAK + 1);
		m_LiveEntities.reserve(ENTITY_PEAK + 1);

		m_EntSignatures.emplace_back(Signature{});
		m_LiveEntities.emplace_back(false);
	};

	EntityManager::~EntityManager() {};

	Entity EntityManager::PopEntity() {
		//assert(m_AvailableEntities.size() != 0 && "No more available Entity ID's left!");
		//if (m_AvailableEntities.empty()) throw std::runtime_error("EntityManager: No available Entity IDs left!");

		Entity id{};

		if (m_AvailableEntities.empty()) { //Entity count more than current max
			++m_EntityCnt;
			m_EntSignatures.push_back(Signature{});
			id = Entity{ m_EntityCnt };
			m_LiveEntities.push_back(true);
		}
		else { //If have previous used entity pushed back into entity queue, pop directly
			id = m_AvailableEntities.front();
			m_AvailableEntities.pop();
			m_LiveEntities[id.index] = true;
		}

		++id.gen;
		return id;
	}

	void EntityManager::KillEntity(Entity ent) {
		m_LiveEntities[ent.index] = false;
	}

	void EntityManager::RecycleEntity(Entity ent) {
		m_EntSignatures[ent.index].reset();
		m_AvailableEntities.push(ent);
	}

	bool EntityManager::IsEntityLive(Entity ent) const {
		return ent.index < m_LiveEntities.size() && m_LiveEntities[ent.index];
	}

	const Signature& EntityManager::GetEntSignature (Entity ent) const {
		return m_EntSignatures[ent.index];
	}

	void EntityManager::SetSignature(Entity ent, Signature sig) {
		m_EntSignatures[ent.index] = sig;
	}

}
