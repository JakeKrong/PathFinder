#pragma once

#include <glm/vec2.hpp>
#include <optional>
#include <span>

namespace engine {

	// Acceptable distance of 2 points to be counted as touching (metres)
	// 1mm is way bigger than float rounding error at level scale, but too small to see in game
	constexpr float EPSILON = 0.001f;

	// A straight wall piece between two points
	struct Segment {
		glm::vec2 a{ 0.0f };
		glm::vec2 b{ 0.0f };
	};

	// direction must be 1 long, or hit distances won't be in metres.
	struct Ray {
		glm::vec2 origin{ 0.f };
		glm::vec2 direction{ 0.f };
		float maxDist = 0.f;
	};

	struct RaycastHit {
		glm::vec2 point{ 0.f };
		glm::vec2 normal{ 0.f };
		float distance = 0.f ;
	};

	// True when two segments cross or touch, including collinear overlap.
	bool Intersects(const Segment& first, const Segment& second);

	// Where the ray hits the segment, or nothing if it misses. The normal faces back towards the ray.
	// A ray running along the segment counts as a miss.
	std::optional<RaycastHit> Raycast(const Ray& ray, const Segment& segment);

	// The closest hit across all the segments, or nothing if the ray misses every one.
	std::optional<RaycastHit> RaycastNearest(const Ray& ray, std::span<const Segment> segmentList);

}
