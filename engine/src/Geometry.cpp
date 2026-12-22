#include "engine/Geometry.h"

#include <algorithm>
#include <cmath>

#include <glm/geometric.hpp>

namespace engine {

	namespace {

		float Cross(const glm::vec2& u, const glm::vec2& v) {
			return u.x * v.y - u.y * v.x;
		}

		// Which side of the infinite line through the segment the point is on.
		// > 0: Anti-clockwise, < 0: Clockwise, 0: Collinear
		float SideOf(const Segment& line, const glm::vec2& point) {
			return Cross(line.b - line.a, point - line.a);
		}

		// True when a SideOf result means the point is within EPSILON of the line.
		// SideOf is distance * line length, so the tolerance is scaled by the length to match.
		bool IsOnLine(const Segment& line, float side) {
			return std::abs(side) <= EPSILON * glm::length(line.b - line.a);
		}

		bool IsWithinBounds(const Segment& line, const glm::vec2& point) {
			float xMax = std::max(line.a.x, line.b.x) + EPSILON;
			float yMax = std::max(line.a.y, line.b.y) + EPSILON;

			float xMin = std::min(line.a.x, line.b.x) - EPSILON;
			float yMin = std::min(line.a.y, line.b.y) - EPSILON;
			
			return(point.x <= xMax && point.y <= yMax &&
				point.x >= xMin && point.y >= yMin);
		}

		// Strict on purpose, zero belongs to neither side.
		bool AreOpposite(float side1, float side2) {
			return (side1 > 0.0f && side2 < 0.0f) || (side1 < 0.0f && side2 > 0.0f);
		}

	}

	bool IsIntersect(const Segment& first, const Segment& second) {
		// Which side of one segment's line each end of the other is on.
		const float secondASide = SideOf(first, second.a);
		const float secondBSide = SideOf(first, second.b);
		const float firstASide = SideOf(second, first.a);
		const float firstBSide = SideOf(second, first.b);

		// One split isn't enough, a segment can straddle the other's infinite line
		// while missing the segment itself. Each must split the other.
		const bool firstSplitsSecond = AreOpposite(secondASide, secondBSide);
		const bool secondSplitsFirst = AreOpposite(firstASide, firstBSide);
		const bool isCrossing = firstSplitsSecond && secondSplitsFirst;

		// An end touches the other segment only if it is on its line (side is close to zero) and within its bounds.
		const bool secondAOnFirst = IsOnLine(first, secondASide) && IsWithinBounds(first, second.a);
		const bool secondBOnFirst = IsOnLine(first, secondBSide) && IsWithinBounds(first, second.b);
		const bool firstAOnSecond = IsOnLine(second, firstASide) && IsWithinBounds(second, first.a);
		const bool firstBOnSecond = IsOnLine(second, firstBSide) && IsWithinBounds(second, first.b);

		return isCrossing
			|| secondAOnFirst || secondBOnFirst
			|| firstAOnSecond || firstBOnSecond;
	}

}
