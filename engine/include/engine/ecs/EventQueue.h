#pragma once
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

#include "engine/ecs/Types.h"

namespace engine {

	//Interface for EventQueue to hold lists of different event types together
	class IEventList {
	public:
		virtual ~IEventList() = default;
		virtual void Clear() = 0;
	};

	//Holds every event of one type, in the order they were published
	template<typename T>
	class EventList : public IEventList {
	public:
		void Add(T event) {
			m_Events.push_back(std::move(event));
		}

		const std::vector<T>& GetAll() const {
			return m_Events;
		}

		void Clear() override {
			m_Events.clear();
		}

	private:
		std::vector<T> m_Events;
	};

	//Allows systems to relay to subsequent systems what happened this step
	//(Whoever runs the step calls Clear at the end of it, so nothing is carried over to the next one)
	class EventQueue {
	public:
		template<typename T>
		void Publish(T event) {
			GetList<T>().Add(std::move(event));
		}

		//Every T published this step, in order. Empty if there are none
		//(Don't publish a T while looping over this, as the events may move in memory. Publishing other types is fine)
		template<typename T>
		const std::vector<T>& Get() {
			return GetList<T>().GetAll();
		}

		//Empties the list of every event type
		void Clear() {
			for (auto& [type, list] : m_Lists) {
				list->Clear();
			}
		}

	private:
		//Finds T's list, creating it the first time T is used
		template<typename T>
		EventList<T>& GetList() {
			std::type_index type = typeid(T);
			auto it = m_Lists.find(type);

			if (it == m_Lists.end()) { //EventList of type T not found, create it
				auto list = CreateScope<EventList<T>>();
				it = m_Lists.emplace(type, std::move(list)).first;
			}
			return *static_cast<EventList<T>*>(it->second.get());
		}

		std::unordered_map<std::type_index, Scope<IEventList>> m_Lists;
	};

}
