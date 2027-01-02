#include <catch2/catch_test_macros.hpp>

#include "engine/ecs/SparseSet.h"
#include "engine/ecs/Types.h"

using namespace engine;

namespace {
	struct TestComp { int val = 0; };
}

TEST_CASE("SparseSet returns the component added for each entity", "[SparseSet]") {
	SparseSet<TestComp> set;
	const Entity a{ 5, 1 };
	const Entity b{ 9, 1 };

	set.Add(a, 11);
	set.Add(b, 22);

	REQUIRE(set.Size() == 2);
	REQUIRE(set.Get(a).val == 11);
	REQUIRE(set.Get(b).val == 22);
	REQUIRE_FALSE(set.Has(Entity{ 6, 1 })); //Inside the sparse array, but holds nothing
	REQUIRE_FALSE(set.Has(Entity{ 500, 1 })); //Past the end of the sparse array
}

TEST_CASE("SparseSet removal leaves the other components correct", "[SparseSet]") {
	SparseSet<TestComp> set;
	const Entity a{ 1, 1 };
	const Entity b{ 2, 1 };
	const Entity c{ 3, 1 };
	set.Add(a, 11);
	set.Add(b, 22);
	set.Add(c, 33);

	SECTION("Removing the first moves the last into its place") {
		set.Remove(a);
		REQUIRE_FALSE(set.Has(a));
		REQUIRE(set.Get(b).val == 22);
		REQUIRE(set.Get(c).val == 33);

		//The moved component must still be removable through its own entity
		set.Remove(c);
		REQUIRE_FALSE(set.Has(c));
		REQUIRE(set.Get(b).val == 22);
		REQUIRE(set.Size() == 1);
	}

	SECTION("Removing the last moves nothing") {
		set.Remove(c);
		REQUIRE_FALSE(set.Has(c));
		REQUIRE(set.Get(a).val == 11);
		REQUIRE(set.Get(b).val == 22);
		REQUIRE(set.Size() == 2);
	}

	SECTION("A removed component can be added again") {
		set.Remove(b);
		set.Add(b, 44);
		REQUIRE(set.Get(a).val == 11);
		REQUIRE(set.Get(b).val == 44);
		REQUIRE(set.Get(c).val == 33);
	}
}

TEST_CASE("SparseSet adding a component twice overwrites the first", "[SparseSet]") {
	SparseSet<TestComp> set;
	const Entity a{ 1, 1 };

	set.Add(a, 11);
	set.Add(a, 22);

	REQUIRE(set.Size() == 1);
	REQUIRE(set.Get(a).val == 22);
}

TEST_CASE("SparseSet stale handle can't reach the component of the entity reusing its index", "[SparseSet]") {
	SparseSet<TestComp> set;
	const Entity stale{ 4, 1 };
	const Entity current{ 4, 2 };
	set.Add(current, 11);

	REQUIRE_FALSE(set.Has(stale));

	set.EntityDestroyed(stale);
	REQUIRE(set.Has(current));
	REQUIRE(set.Get(current).val == 11);
}

TEST_CASE("SparseSet ignores a destroyed entity that holds no component", "[SparseSet]") {
	SparseSet<TestComp> set;
	const Entity a{ 1, 1 };
	set.Add(a, 11);

	set.EntityDestroyed(Entity{ 2, 1 });
	set.EntityDestroyed(Entity{ ENTITY_PEAK * 2, 1 });

	REQUIRE(set.Size() == 1);
	REQUIRE(set.Get(a).val == 11);
}

TEST_CASE("SparseSet grows past the estimated entity peak", "[SparseSet]") {
	SparseSet<TestComp> set;
	const Entity first{ 1, 1 };
	const Entity beyond{ ENTITY_PEAK * 2, 1 };

	set.Add(first, 11);
	set.Add(beyond, 22);

	REQUIRE(set.Get(first).val == 11);
	REQUIRE(set.Get(beyond).val == 22);
}
