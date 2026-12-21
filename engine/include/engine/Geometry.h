#pragma once

#include <glm/vec2.hpp>

namespace engine {

	// A straight wall piece between two points
	struct Segment {
		glm::vec2 a{ 0.0f };
		glm::vec2 b{ 0.0f };
	};

	// True when two segments cross or touch, including collinear overlap.
	bool IsIntersect(const Segment& first, const Segment& second);

}
