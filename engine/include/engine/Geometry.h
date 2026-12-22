#pragma once

#include <glm/vec2.hpp>

namespace engine {

	// Acceptable distance of 2 points to be counted as touching (metres)
	// 1 mm is far bigger than float rounding error at level scale, but too small to see in game
	constexpr float EPSILON = 0.001f;

	// A straight wall piece between two points
	struct Segment {
		glm::vec2 a{ 0.0f };
		glm::vec2 b{ 0.0f };
	};

	// True when two segments cross or touch, including collinear overlap.
	bool IsIntersect(const Segment& first, const Segment& second);

}
