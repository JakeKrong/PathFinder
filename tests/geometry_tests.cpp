#include <catch2/catch_test_macros.hpp>

#include "engine/Geometry.h"

using engine::IsIntersect;
using engine::Segment;

TEST_CASE("Segments that cross in an X intersect", "[geometry][intersects]")
{
	const Segment rising{ { 0.0f, 0.0f }, { 2.0f, 2.0f } };
	const Segment falling{ { 0.0f, 2.0f }, { 2.0f, 0.0f } };

	REQUIRE(IsIntersect(rising, falling));
}

TEST_CASE("Segments whose infinite lines cross beyond one segment's end do not intersect", "[geometry][intersects]")
{
	// The vertical line x = 5 crosses the line y = 0, but only past the end of the floor.
	const Segment floor{ { 0.0f, 0.0f }, { 2.0f, 0.0f } };
	const Segment distantWall{ { 5.0f, -1.0f }, { 5.0f, 1.0f } };

	// Each order fails a different half of the check, so both are needed.
	REQUIRE_FALSE(IsIntersect(floor, distantWall));
	REQUIRE_FALSE(IsIntersect(distantWall, floor));
}

TEST_CASE("Segments that touch and are collinear counts as intersects", "[geometry][intersects]") {

	const Segment a{ { 0.0f, 0.0f }, { 2.0f, 2.0f } };
	const Segment b{ { 2.0f, 2.0f }, { 3.0f, 3.0f } };
	const Segment c{ { 4.0f, 4.0f }, { 6.0f, 6.0f } };

	// 2 segments touching on either one of their ends
	REQUIRE(IsIntersect(a, b));

	// Collinear segments but not touching
	REQUIRE_FALSE(IsIntersect(a, c));
}

TEST_CASE("A segment inside a diagonal's bounds but off the diagonal does not intersect", "[geometry][intersects]")
{
	// At x = 3 the diagonal is at y = 3, well above the short wall.
	const Segment diagonal{ { 0.0f, 0.0f }, { 4.0f, 4.0f } };
	const Segment shortWall{ { 3.0f, 0.0f }, { 3.0f, 1.0f } };

	REQUIRE_FALSE(IsIntersect(diagonal, shortWall));
	REQUIRE_FALSE(IsIntersect(shortWall, diagonal));
}

TEST_CASE("Segments that meet in a 'T' intersect", "[geometry][intersects]")
{
	// Only one of the four ends touches, so each order relies on a different check.
	const Segment floor{ { 0.0f, 0.0f }, { 4.0f, 0.0f } };
	const Segment wall{ { 2.0f, 0.0f }, { 2.0f, 2.0f } };

	REQUIRE(IsIntersect(floor, wall));
	REQUIRE(IsIntersect(wall, floor));
}

TEST_CASE("A collinear segment contained in a longer one intersects", "[geometry][intersects]")
{
	const Segment longWall{ { 0.0f, 0.0f }, { 6.0f, 0.0f } };
	const Segment innerWall{ { 2.0f, 0.0f }, { 4.0f, 0.0f } };

	REQUIRE(IsIntersect(longWall, innerWall));
	REQUIRE(IsIntersect(innerWall, longWall));
}
