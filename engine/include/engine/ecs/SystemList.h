#pragma once
#include <algorithm>
#include <iterator>
#include <typeindex>
#include <utility>
#include <vector>

#include <assert.h>

#include "engine/ecs/Types.h"
#include "engine/ecs/ISystem.h"

namespace engine {

	//Owns the systems and runs them (ordered by registration sequence)
	class SystemList {
	public:
		//Creates a T from args, adds it to the end of the list and returns it
		template<typename T, typename... Args>
		T& Register(Args&&... args) {
			std::type_index type = typeid(T);
			auto it = std::ranges::find(m_SystemTypes, type);
			assert(it == m_SystemTypes.end() && "Registering an already registered system!");
			if (it != m_SystemTypes.end()) return static_cast<T&>(*m_Systems[std::distance(m_SystemTypes.begin(), it)]);

			auto system = CreateScope<T>(std::forward<Args>(args)...);
			T& systemRef = *system;

			m_Systems.emplace_back(std::move(system));
			m_SystemTypes.push_back(type);
			return systemRef;
		}

		//Runs every system once, in order
		void Update(Registry& reg, CommandBuffer& commands, float dt);

	private:
		std::vector<Scope<ISystem>> m_Systems;
		std::vector<std::type_index> m_SystemTypes;
	};

}
