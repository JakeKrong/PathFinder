#pragma once
#include <cstdint>
#include <bitset>
#include <memory>
#include <utility>

#include <functional>

namespace engine {

	struct Entity {
		std::uint32_t index{};
		std::uint32_t gen{};

		bool operator==(const Entity& entity) const {
			return index == entity.index && gen == entity.gen;
		}
	};

	using ComponentID = std::uint16_t;

	constexpr int ENTITY_PEAK = 1000;			//Expected peak for entity count (not restrictive)
	constexpr ComponentID COMPONENT_CAP = 16;	//Cap for component types

	using Signature = std::bitset<COMPONENT_CAP>;

	template<typename T>
	using Scope = std::unique_ptr<T>;

	template<typename T, typename... Args>
	Scope<T> CreateScope(Args&&... args) {
		return std::make_unique<T>(std::forward<Args>(args)...);
	}

}

template<>
struct std::hash<engine::Entity> {
	std::size_t operator()(const engine::Entity k) const noexcept {
		const std::uint64_t packed = (std::uint64_t{ k.index } << 32) | k.gen;
		return std::hash<std::uint64_t>{}(packed);
	}
};