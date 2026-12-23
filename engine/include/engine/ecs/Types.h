#pragma once
#include <cstdint>
#include <bitset>
#include <memory>
#include <utility>

namespace engine {

	using Entity = std::uint16_t;
	using ComponentID = std::uint16_t;

	constexpr Entity ENTITY_CAP = 1000;			//Expected upper limit for entity count
	constexpr ComponentID COMPONENT_CAP = 16;	//Cap for component types

	using Signature = std::bitset<COMPONENT_CAP>;

	template<typename T>
	using Scope = std::unique_ptr<T>;

	template<typename T, typename... Args>
	Scope<T> CreateScope(Args&&... args) {
		return std::make_unique<T>(std::forward<Args>(args)...);
	}

}
