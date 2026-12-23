#include "engine/Geometry.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include <glm/geometric.hpp>

namespace engine {

	namespace {

		// How close to parallel a ray and segment can be before a raycast counts as a miss.
		// This is about the angle between them, not a distance, so it is separate from EPSILON.
		constexpr float PARALLEL_TOLERANCE = 1e-6f;

		float Cross(const glm::vec2& u, const glm::vec2& v) {
			return u.x * v.y - u.y * v.x;
		}

		// Which side of the infinite line through the segment the point is on.
		// > 0: Anti-clockwise, < 0: Clockwise, 0: Collinear
		float SideOf(const Segment& segment, const glm::vec2& point) {
			return Cross(segment.b - segment.a, point - segment.a);
		}

		// True when a SideOf result means the point is within EPSILON of the line.
		// SideOf is distance * line length, so the tolerance is scaled by the length to match.
		bool IsOnLine(const Segment& segment, float side) {
			return std::abs(side) <= EPSILON * glm::length(segment.b - segment.a);
		}

		bool IsWithinBounds(const Segment& segment, const glm::vec2& point) {
			float xMax = std::max(segment.a.x, segment.b.x) + EPSILON;
			float yMax = std::max(segment.a.y, segment.b.y) + EPSILON;

			float xMin = std::min(segment.a.x, segment.b.x) - EPSILON;
			float yMin = std::min(segment.a.y, segment.b.y) - EPSILON;
			
			return(point.x <= xMax && point.y <= yMax &&
				point.x >= xMin && point.y >= yMin);
		}

		// Strict on purpose, zero belongs to neither side.
		bool AreOpposite(float side1, float side2) {
			return (side1 > 0.0f && side2 < 0.0f) || (side1 < 0.0f && side2 > 0.0f);
		}

	}

	bool Intersects(const Segment& first, const Segment& second) {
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

	std::optional<RaycastHit> Raycast(const Ray& ray, const Segment& segment) {
		const glm::vec2 segmentDir = segment.b - segment.a;
		const glm::vec2 toSegment = segment.a - ray.origin;

		// Both are scaled by the segment's length, which cancels out in the division.
		const float denom = Cross(ray.direction, segmentDir);

		// Parallel, or the segment has no length. Must come before dividing by denom.
		if (std::abs(denom) <= PARALLEL_TOLERANCE * glm::length(segmentDir)) return std::nullopt;

		const float distanceScaled = Cross(toSegment, segmentDir);
		const float distance = distanceScaled / denom;
		const float segmentFraction = Cross(toSegment, ray.direction) / denom;

		if (distance > ray.maxDist || distance < 0) return std::nullopt;

		// EPSILON is in metres, so divide by the length to get a fraction of the segment
		// Rounding would let a ray slip through a corner shared by two segments without this check
		const float endTolerance = EPSILON / glm::length(segmentDir);
		if (segmentFraction < -endTolerance || segmentFraction > 1 + endTolerance) return std::nullopt;

		// The segment's direction turned by 90 degrees and normalised
		glm::vec2 normal = glm::normalize(glm::vec2{ -segmentDir.y, segmentDir.x });

		// Which side it faces depends on the order of the segment's ends, so turn it if it points the same way as the ray
		if (glm::dot(normal, ray.direction) > 0) normal = -normal;

		RaycastHit hit;
		hit.distance = distance;
		hit.point = ray.origin + ray.direction * distance;
		hit.normal = normal;

		return hit;
	}

	std::optional<RaycastHit> RaycastNearest(const Ray& ray, std::span<const Segment> segmentList) {
		RaycastHit nearestHit;
		nearestHit.distance = std::numeric_limits<float>::infinity();

		for (const Segment& segment : segmentList) {
			const auto hit = Raycast(ray, segment);
			if (hit.has_value() && hit->distance < nearestHit.distance) {
				nearestHit = hit.value();
			}
		}
		if (nearestHit.distance == std::numeric_limits<float>::infinity()) return std::nullopt;

		return nearestHit;
	}
}
