#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <glm/geometric.hpp>

#include <optional>
#include <vector>

#include "engine/Geometry.h"

using engine::Intersects;
using engine::Raycast;
using engine::RaycastNearest;

using engine::Segment;
using engine::Ray;
using engine::RaycastHit;

// Intersection Tests

TEST_CASE("Segments that cross in an X intersect", "[geometry][intersects]")
{
	const Segment rising{ { 0.0f, 0.0f }, { 2.0f, 2.0f } };
	const Segment falling{ { 0.0f, 2.0f }, { 2.0f, 0.0f } };

	REQUIRE(Intersects(rising, falling));
}

TEST_CASE("Segments whose infinite lines cross beyond one segment's end do not intersect", "[geometry][intersects]")
{
	// The vertical line x = 5 crosses the line y = 0, but only past the end of the floor.
	const Segment floor{ { 0.0f, 0.0f }, { 2.0f, 0.0f } };
	const Segment distantWall{ { 5.0f, -1.0f }, { 5.0f, 1.0f } };

	// Each order fails a different half of the check, so both are needed.
	REQUIRE_FALSE(Intersects(floor, distantWall));
	REQUIRE_FALSE(Intersects(distantWall, floor));
}

TEST_CASE("Parallel segments side by side do not intersect", "[geometry][intersects]")
{
	const Segment floor{ { 0.0f, 0.0f }, { 4.0f, 0.0f } };
	const Segment ceiling{ { 0.0f, 1.0f }, { 4.0f, 1.0f } };
	const Segment ceilingReversed{ { 4.0f, 1.0f }, { 0.0f, 1.0f } };

	REQUIRE_FALSE(Intersects(floor, ceiling));
	REQUIRE_FALSE(Intersects(floor, ceilingReversed));
}

TEST_CASE("Segments that touch and are collinear counts as intersects", "[geometry][intersects]") {

	const Segment a{ { 0.0f, 0.0f }, { 2.0f, 2.0f } };
	const Segment b{ { 2.0f, 2.0f }, { 3.0f, 3.0f } };
	const Segment c{ { 4.0f, 4.0f }, { 6.0f, 6.0f } };

	// 2 segments touching on either one of their ends
	REQUIRE(Intersects(a, b));

	// Collinear segments but not touching
	REQUIRE_FALSE(Intersects(a, c));
}

TEST_CASE("A segment inside a diagonal's bounds but off the diagonal does not intersect", "[geometry][intersects]")
{
	// At x = 3 the diagonal is at y = 3, well above the short wall.
	const Segment diagonal{ { 0.0f, 0.0f }, { 4.0f, 4.0f } };
	const Segment shortWall{ { 3.0f, 0.0f }, { 3.0f, 1.0f } };

	REQUIRE_FALSE(Intersects(diagonal, shortWall));
	REQUIRE_FALSE(Intersects(shortWall, diagonal));
}

TEST_CASE("Segments that meet in a 'T' intersect", "[geometry][intersects]")
{
	// Only one of the four ends touches, so each order relies on a different check.
	const Segment floor{ { 0.0f, 0.0f }, { 4.0f, 0.0f } };
	const Segment wall{ { 2.0f, 0.0f }, { 2.0f, 2.0f } };

	REQUIRE(Intersects(floor, wall));
	REQUIRE(Intersects(wall, floor));
}

TEST_CASE("A collinear segment contained in a longer one intersects", "[geometry][intersects]")
{
	const Segment longWall{ { 0.0f, 0.0f }, { 6.0f, 0.0f } };
	const Segment innerWall{ { 2.0f, 0.0f }, { 4.0f, 0.0f } };

	REQUIRE(Intersects(longWall, innerWall));
	REQUIRE(Intersects(innerWall, longWall));
}

TEST_CASE("A touch missed only by rounding error still intersects", "[geometry][intersects]")
{
	// The second wall starts 10% of the way along the first, but 0.3 and 0.7 can't be stored exactly.
	const Segment slanted{ { 0.0f, 0.0f }, { 3.0f, 7.0f } };
	const Segment branch{ { 0.3f, 0.7f }, { 7.3f, -2.3f } };

	REQUIRE(Intersects(slanted, branch));
	REQUIRE(Intersects(branch, slanted));
}

TEST_CASE("Segments with a real 1 cm gap do not intersect", "[geometry][intersects]")
{
	const Segment floor{ { 0.0f, 0.0f }, { 4.0f, 0.0f } };
	const Segment wall{ { 2.0f, 0.01f }, { 2.0f, 2.0f } };

	REQUIRE_FALSE(Intersects(floor, wall));
	REQUIRE_FALSE(Intersects(wall, floor));
}

TEST_CASE("A gap smaller than epsilon counts as touching on a long wall", "[geometry][intersects]")
{
	// Half a millimetre apart. SideOf grows with wall length, so the tolerance must too.
	const Segment longFloor{ { 0.0f, 0.0f }, { 10.0f, 0.0f } };
	const Segment wall{ { 5.0f, 0.0005f }, { 5.0f, 2.0f } };

	REQUIRE(Intersects(longFloor, wall));
	REQUIRE(Intersects(wall, longFloor));
}

TEST_CASE("A gap larger than epsilon does not count as touching on a short wall", "[geometry][intersects]")
{
	// Nearly 6 mm apart, but SideOf is tiny because the first wall is only 14 cm long.
	const Segment shortWall{ { 0.0f, 0.0f }, { 0.1f, 0.1f } };
	const Segment branch{ { 0.054f, 0.046f }, { 1.054f, -0.954f } };

	REQUIRE_FALSE(Intersects(shortWall, branch));
	REQUIRE_FALSE(Intersects(branch, shortWall));
}


// Raycast Tests

TEST_CASE("A ray pointing at a wall hits it at the right distance", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {5.f, -1.f}, {5.f, 3.f} };

	std::optional<RaycastHit> raycastHit = Raycast(ray, wall);

	REQUIRE(raycastHit.has_value());
	REQUIRE_THAT(raycastHit.value().distance, Catch::Matchers::WithinAbs(5.f, engine::EPSILON));
	REQUIRE_THAT(raycastHit.value().point.x, Catch::Matchers::WithinAbs(5.f, engine::EPSILON));
	REQUIRE_THAT(raycastHit.value().point.y, Catch::Matchers::WithinAbs(0.f, engine::EPSILON));
}

TEST_CASE("A ray pointing at a wall does not hit due to exceeding max distance", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {11.f, -1.f}, {11.f, 3.f} };

	std::optional<RaycastHit> raycastHit = Raycast(ray, wall);

	REQUIRE_FALSE(raycastHit.has_value());
}

TEST_CASE("A ray does not hit a wall behind it", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {-5.f, -1.f}, {-5.f, 3.f} };

	std::optional<RaycastHit> raycastHit = Raycast(ray, wall);

	REQUIRE_FALSE(raycastHit.has_value());
}

TEST_CASE("A ray misses when it passes a segment's a end", "[geometry][raycast]")
{
	// Horizontal ray, segment fraction is -1
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {3.f, 1.f}, {3.f, 2.f} };

	std::optional<RaycastHit> raycastHit = Raycast(ray, wall);

	REQUIRE_FALSE(raycastHit.has_value());
}

TEST_CASE("A ray misses when it passes a segment's b end", "[geometry][raycast]")
{
	// Vertical ray, segment fraction is 1.5
	const Ray ray{ {0.f,0.f}, { 0.f,1.f }, 10.f };
	const Segment wall{ {3.f, 3.f}, {1.f, 3.f} };

	std::optional<RaycastHit> raycastHit = Raycast(ray, wall);

	REQUIRE_FALSE(raycastHit.has_value());
}

TEST_CASE("A ray misses a segment parallel to it", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment above{ {2.f, 1.f}, {6.f, 1.f} };
	const Segment below{ {2.f, -1.f}, {6.f, -1.f} };

	REQUIRE_FALSE(Raycast(ray, above).has_value());
	REQUIRE_FALSE(Raycast(ray, below).has_value());
}

TEST_CASE("A ray running along a segment misses it", "[geometry][raycast]")
{
	// Without a parallel check this divides 0 by 0, and nan slips past every comparison.
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {2.f, 0.f}, {6.f, 0.f} };

	REQUIRE_FALSE(Raycast(ray, wall).has_value());
}

TEST_CASE("A ray misses a segment with no length", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment point{ {3.f, 0.f}, {3.f, 0.f} };

	REQUIRE_FALSE(Raycast(ray, point).has_value());
}

TEST_CASE("A hit's normal faces back towards the ray", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {5.f, -1.f}, {5.f, 3.f} };

	const auto hit = Raycast(ray, wall);

	REQUIRE(hit.has_value());
	REQUIRE_THAT(hit->normal.x, Catch::Matchers::WithinAbs(-1.f, engine::EPSILON));
	REQUIRE_THAT(hit->normal.y, Catch::Matchers::WithinAbs(0.f, engine::EPSILON));
}

TEST_CASE("A hit's normal is the same when the segment's ends are swapped", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const Segment wall{ {5.f, 3.f}, {5.f, -1.f} };

	const auto hit = Raycast(ray, wall);

	REQUIRE(hit.has_value());
	REQUIRE_THAT(hit->normal.x, Catch::Matchers::WithinAbs(-1.f, engine::EPSILON));
	REQUIRE_THAT(hit->normal.y, Catch::Matchers::WithinAbs(0.f, engine::EPSILON));
}

// Nearest Raycast Tests

TEST_CASE("RaycastNearest returns nothing for an empty list", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, { 1.f,0.f }, 10.f };
	const std::vector<Segment> noSegments;

	REQUIRE_FALSE(RaycastNearest(ray, noSegments).has_value());
}

TEST_CASE("RaycastNearest returns the closest hit when the farther segment is listed first", "[geometry][raycast]")
{
	const Ray ray{ {0.f,0.f}, glm::normalize(glm::vec2{ 1.f,1.f }), 10.f };
	const Segment nearWall{ {3.f, 10.f}, {3.f, -10.f} };
	const Segment farWall{ {4.f, 10.f}, {4.f, -10.f} };
	const std::vector<Segment> segmentList{ farWall, nearWall };

	const std::optional<RaycastHit> nearestHit = RaycastNearest(ray, segmentList);

	REQUIRE(nearestHit.has_value());
	// The diagonal of a 3 by 3 square.
	REQUIRE_THAT(nearestHit->distance, Catch::Matchers::WithinAbs(4.2426f, engine::EPSILON));
	REQUIRE_THAT(nearestHit->point.x, Catch::Matchers::WithinAbs(3.f, engine::EPSILON));
	REQUIRE_THAT(nearestHit->point.y, Catch::Matchers::WithinAbs(3.f, engine::EPSILON));
}

TEST_CASE("A ray aimed at a corner shared by two segments does not slip through", "[geometry][raycast]")
{
	// These numbers make rounding put the hit just past the end of both segments.
	const glm::vec2 corner{ 3.9f, 2.9f };
	const Ray ray{ {0.f,0.f}, glm::normalize(corner), 20.f };
	const std::vector<Segment> segmentList{ { {1.f, 8.f}, corner }, { corner, {5.f, 0.f} } };

	const std::optional<RaycastHit> nearestHit = RaycastNearest(ray, segmentList);

	REQUIRE(nearestHit.has_value());
	REQUIRE_THAT(nearestHit->point.x, Catch::Matchers::WithinAbs(corner.x, engine::EPSILON));
	REQUIRE_THAT(nearestHit->point.y, Catch::Matchers::WithinAbs(corner.y, engine::EPSILON));
}
