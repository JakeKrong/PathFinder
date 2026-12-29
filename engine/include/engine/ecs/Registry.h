#pragma once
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
		SparseSet<T>& GetComponentArray() {
			return m_CompManager->GetComponentArray<T>();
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
			return m_CompManager->GetComponentArray<T>().GetAllTEntityComponent();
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
