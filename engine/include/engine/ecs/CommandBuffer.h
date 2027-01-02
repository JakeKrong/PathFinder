#pragma once
#include <functional>
#include <utility>
#include <vector>

#include "engine/ecs/Types.h"
#include "engine/ecs/Registry.h"

namespace engine {

	//Queue for component changes that aren't safe while a query is looping. Instead, applies them together at the end of the step
	class CommandBuffer {
	public:
		//Queues adding the component (T must be copyable, as std::function needs to be able to copy what it stores)
		template<typename T>
		void AddComponent(Entity ent, T component) {
			m_Commands.push_back([ent, component = std::move(component)](Registry& reg) {
				reg.AddComponentToEntity<T>(ent, component);
			});
		}

		//Queues removing the component (Does nothing when applied if the entity no longer holds it)
		template<typename T>
		void RemoveComponent(Entity ent) {
			m_Commands.push_back([ent](Registry& reg) {
				if (reg.EntityHasComponent<T>(ent)) reg.RemoveComponentFromEntity<T>(ent);
			});
		}

		//Runs every command in the order it was queued, reaps the destroyed entities, then empties the queue
		//(Only call at the end of the step, never inside a query)
		void Apply(Registry& reg);

		//Drops every queued command without running it
		//Used during registry reset (as generations reset and an old command could match a new entity)
		void Clear();

	private:
		std::vector<std::function<void(Registry&)>> m_Commands;
	};

}
