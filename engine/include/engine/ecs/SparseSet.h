#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include <assert.h>
#include <stdexcept>

#include "engine/ecs/Types.h"

namespace engine {

	//Interface for ComponentManager to hold sets of different component types together
	class ISparseSet {
	public:
		virtual ~ISparseSet() = default;
		virtual void EntityDestroyed(Entity ent) = 0;
	};

	//Holds one component type, and Components are packed with no gaps which allows for faster looping/iteration
	//(Adding can move them in memory and removing can reorder them, so don't hold a T& across either)
	template<typename T>
	class SparseSet : public ISparseSet {
	public:
		SparseSet() {
			m_Sparse.reserve(ENTITY_PEAK);
		}

		template<typename... Args>
		void Add(Entity ent, Args&&... args) {
			T component{ std::forward<Args>(args)... };

			if (ent.index >= m_Sparse.size()) m_Sparse.resize(std::size_t{ ent.index } + 1, NO_COMPONENT);

			const std::uint32_t position = m_Sparse[ent.index];

			//Overwrites the component if the entity already holds one
			if (position != NO_COMPONENT) {
				assert(m_Entities[position] == ent && "Index still holds a component from another generation!");
				if (m_Entities[position] == ent) m_Components[position] = std::move(component);
				return;
			}

			m_Sparse[ent.index] = static_cast<std::uint32_t>(m_Components.size());
			m_Components.push_back(std::move(component));
			m_Entities.push_back(ent);
		}

		void Remove(Entity ent) {
			assert(Has(ent) && "Removing a component unassigned to an entity!");
			if (!Has(ent)) return;

			const std::uint32_t removed = m_Sparse[ent.index];
			const std::size_t last = m_Components.size() - 1;

			if (removed != last) {
				m_Components[removed] = std::move(m_Components[last]);
				m_Entities[removed] = m_Entities[last];
				m_Sparse[m_Entities[removed].index] = removed;
			}

			m_Sparse[ent.index] = NO_COMPONENT;
			m_Components.pop_back();
			m_Entities.pop_back();
		}

		void EntityDestroyed(Entity ent) override {
			if (Has(ent)) Remove(ent);
		}

		//Compares the whole handle so a stale one never matches the entity that reused its index
		bool Has(Entity ent) const {
			if (ent.index >= m_Sparse.size()) return false;

			const std::uint32_t position = m_Sparse[ent.index];
			return position != NO_COMPONENT && m_Entities[position] == ent;
		}

		T& Get(Entity ent) {
			assert(Has(ent) && "Trying to get a component unassigned to an entity");
			if (!Has(ent)) throw std::out_of_range("SparseSet: entity holds no component of this type!");

			return m_Components[m_Sparse[ent.index]];
		}

		std::size_t Size() const {
			return m_Components.size();
		}

		//Read-only list of the entities holding this component (in same order of component)
		const std::vector<Entity>& GetEntities() const {
			return m_Entities;
		}

		std::vector<std::pair<Entity, T&>> GetAllTEntityComponent() { //For testing only
			std::vector<std::pair<Entity, T&>> entComponent;

			for (std::size_t i = 0; i < m_Components.size(); ++i) {
				entComponent.emplace_back(m_Entities[i], m_Components[i]);
			}
			return entComponent;
		}

	private:
		//To mark entity index that holds no component
		static constexpr std::uint32_t NO_COMPONENT = std::numeric_limits<std::uint32_t>::max();

		std::vector<std::uint32_t> m_Sparse;	// To track Entity to Component index
		std::vector<Entity> m_Entities;			// To track Component to Entity index
		std::vector<T> m_Components;			// Actual vector storing the components
	};

}
