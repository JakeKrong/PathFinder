#pragma once
#include <unordered_map>
#include <typeindex>

#include <assert.h>
#include <stdexcept>

#include "engine/ecs/Types.h"
#include "engine/ecs/SparseSet.h"

namespace engine {

	class ComponentManager {
	public:
		ComponentManager() {};

		template<typename T>
		void RegisterComponent() {
			std::type_index typeInd = typeid(T);

			assert(m_ComponentTypeIds.find(typeInd) == m_ComponentTypeIds.end() && "Component Type already registered!");
			assert(m_CurrComponentId < COMPONENT_CAP && "Entity has surpassed allowed component cap!");

			m_ComponentTypeIds.insert({ typeInd, m_CurrComponentId });
			m_ComponentTypeArraysMap.insert({ typeInd, CreateScope<SparseSet<T>>() });

			++m_CurrComponentId;
		}

		template<typename T>
		ComponentID GetComponentID() {
			auto it = m_ComponentTypeIds.find(typeid(T));
			assert(it != m_ComponentTypeIds.end() && "Component Type is not registered!");

			if (it == m_ComponentTypeIds.end()) throw std::out_of_range("GetComponentID: component type is not registered!");

			return it->second;
		}

		template<typename T>
		SparseSet<T>& GetComponentArray() {
			auto it = m_ComponentTypeArraysMap.find(typeid(T));
			assert(it != m_ComponentTypeArraysMap.end() && "Trying to Get a Non-Registered Component's Array!");

			if (it == m_ComponentTypeArraysMap.end()) throw std::out_of_range("GetComponentArray: component type is not registered!");

			return *static_cast<SparseSet<T>*>(it->second.get());
		}

		template<typename T, typename... Args>
		void AddComponent(Entity ent, Args&&...args) {
			std::type_index componentInd = typeid(T);
			assert(m_ComponentTypeIds.find(componentInd) != m_ComponentTypeIds.end() && "Component Type is not registered!");

			GetComponentArray<T>().Add(ent, std::forward<Args>(args)...);
		}

		template<typename T>
		void RemoveComponent(Entity ent) {
			GetComponentArray<T>().Remove(ent);
		}

		template<typename T>
		T& GetComponent(Entity ent) {
			return GetComponentArray<T>().Get(ent);
		}

		template<typename T>
		bool SigHasComponent(Signature sig) {
			return sig[GetComponentID<T>()];
		}

		void DestroyEntComponents(Entity ent, Signature entSig) {
			for (auto& [typeInd, compId] : m_ComponentTypeIds) {
				if (entSig[compId]) m_ComponentTypeArraysMap.at(typeInd)->EntityDestroyed(ent);
			}
		}

	private:
		std::unordered_map<std::type_index, ComponentID> m_ComponentTypeIds{};
		std::unordered_map<std::type_index, Scope<ISparseSet>> m_ComponentTypeArraysMap{};
		ComponentID m_CurrComponentId = 0;
	};

}
