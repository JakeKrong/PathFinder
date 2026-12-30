#pragma once
#include <tuple>
#include <utility>
#include <vector>

#include "engine/ecs/Types.h"
#include "engine/ecs/EntityManager.h"
#include "engine/ecs/ComponentManager.h"
#include "engine/ecs/SystemManager.h"
#include "engine/ecs/EventQueue.h"

namespace engine {

	class Registry {
	public:
		Registry();

	//Disable copying, only allow moving
		Registry(const Registry&) = delete;
		Registry(Registry&&) noexcept = default;

		void ResetManagers();

	// *** Entity functions ***//
		Entity CreateEntity();
		void DestroyEntity(Entity);
		void ReapDestroyed();
		bool IsEntityLive(Entity) const;

	// *** Component functions ***//
		template<typename T>
		void RegisterComponent() {
			m_CompManager->RegisterComponent<T>();
		}

		//Adding / removing from a destroyed or stale entity does nothing, as it may have been destroyed earlier in the same step
		template<typename T, typename...Args>
		void AddComponentToEntity(Entity ent, Args&&... args) {
			if (!m_EntManager->IsEntityLive(ent)) return;

			Signature oldEnttSig = m_EntManager->GetEntSignature(ent);
			m_CompManager->AddComponent<T>(ent, std::forward<Args>(args)...);

			Signature newEnttSig = oldEnttSig; 
			newEnttSig.set(m_CompManager->GetComponentID<T>(), true);

			m_EntManager->SetSignature(ent, newEnttSig);
			m_SysManager->EntitySigChanged(ent, oldEnttSig, newEnttSig);
		}

		template<typename T>
		void RemoveComponentFromEntity(Entity ent) {
			if (!m_EntManager->IsEntityLive(ent)) return;

			Signature oldEnttSig = m_EntManager->GetEntSignature(ent);
			m_CompManager->RemoveComponent<T>(ent);

			Signature newEnttSig = oldEnttSig;
			newEnttSig.set(m_CompManager->GetComponentID<T>(), false);

			m_EntManager->SetSignature(ent, newEnttSig);
			m_SysManager->EntitySigChanged(ent, oldEnttSig, newEnttSig);
		}

		template<typename T>
		ComponentID GetComponentID() {
			return m_CompManager->GetComponentID<T>();
		}

		template<typename T>
		T& GetEntityComponent(Entity ent) {
			return m_CompManager->GetComponent<T>(ent);
		}

		template<typename T>
		SparseSet<T>& GetComponentSet() {
			return m_CompManager->GetComponentSet<T>();
		}

		template<typename T>
		bool EntityHasComponent(const Entity& ent) {
			if (!m_EntManager->IsEntityLive(ent)) return false;

			Signature enttSig = m_EntManager->GetEntSignature(ent);
			ComponentID compId = m_CompManager->GetComponentID<T>();
			return (enttSig[compId]);
		}

		//For testing only
		template<typename T>
		std::vector<std::pair<Entity, T&>>GetAllComponents() {
			return m_CompManager->GetComponentSet<T>().GetAllTEntityComponent();
		}

		//Calls func(Entity, Ts&...) once for every live entity holding all of Ts (order not fixed)
		//(func may change component values and destroy entities, but must not add/remove any of Ts or call ReapDestroyed)
		template<typename... Ts, typename Func>
		void Query(Func&& func) {
			static_assert(sizeof...(Ts) > 0, "Query needs at least one component type!");

			//Look the sets up once here, not once per entity
			std::tuple<SparseSet<Ts>&...> sets{ GetComponentSet<Ts>()... };

			//A match has to be in every set, so only the shortest list needs looping over
			const std::vector<Entity>* shortestEntSet = nullptr;
			auto keepShortest = [&](const std::vector<Entity>& entities) {
				if (!shortestEntSet || entities.size() < shortestEntSet->size()) shortestEntSet = &entities;
			};
			(keepShortest(std::get<SparseSet<Ts>&>(sets).GetEntities()), ...);

			for (Entity ent : *shortestEntSet) {
				//Destroyed entities stay in the sets until ReapDestroyed
				if (!m_EntManager->IsEntityLive(ent)) continue;

				const bool hasAll = (std::get<SparseSet<Ts>&>(sets).Has(ent) && ...);
				if (!hasAll) continue;

				func(ent, std::get<SparseSet<Ts>&>(sets).Get(ent)...);
			}
		}

	// *** System functions ***//
		template<typename T>
		T& RegisterSystem() {
			return m_SysManager->RegisterSys<T>();
		}

		template<typename T>
		void SetSystemSignature(Signature sig) {
			m_SysManager->SetSignature<T>(sig);
		}

	// *** Event Queue functions ***//
		EventQueue& GetEventQueue();

	private:
		Scope<EntityManager> m_EntManager;
		Scope<ComponentManager> m_CompManager;
		Scope<SystemManager> m_SysManager;
		Scope<EventQueue> m_EventQ;

		//Killed this frame, not yet structurally removed
		std::vector<Entity> m_PendingReap;
	};

}
