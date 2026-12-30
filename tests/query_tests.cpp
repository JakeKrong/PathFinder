#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <vector>

#include "engine/ecs/Registry.h"
#include "engine/ecs/Types.h"

using namespace engine;

namespace {
	struct CompA { int val = 0; };
	struct CompB { int val = 0; };

	Registry MakeRegistry() {
		Registry reg;
		reg.RegisterComponent<CompA>();
		reg.RegisterComponent<CompB>();
		return reg;
	}
}

TEST_CASE("Query visits only the entities holding every requested component", "[Query]") {
	Registry reg = MakeRegistry();

	Entity onlyA = reg.CreateEntity();
	Entity onlyB = reg.CreateEntity();
	Entity both = reg.CreateEntity();
	reg.CreateEntity(); //Holds neither

	reg.AddComponentToEntity<CompA>(onlyA, 1);
	reg.AddComponentToEntity<CompB>(onlyB, 2);
	reg.AddComponentToEntity<CompA>(both, 3);
	reg.AddComponentToEntity<CompB>(both, 4);

	std::vector<Entity> visited;
	reg.Query<CompA, CompB>([&](Entity ent, CompA& a, CompB& b) {
		visited.push_back(ent);
		REQUIRE(a.val == 3);
		REQUIRE(b.val == 4);
	});

	REQUIRE(visited == std::vector<Entity>{ both });
}

TEST_CASE("Query skips an entity destroyed but not reaped yet", "[Query]") {
	Registry reg = MakeRegistry();

	Entity destroyed = reg.CreateEntity();
	Entity live = reg.CreateEntity();
	for (Entity ent : { destroyed, live }) {
		reg.AddComponentToEntity<CompA>(ent, 1);
		reg.AddComponentToEntity<CompB>(ent, 2);
	}

	reg.DestroyEntity(destroyed);

	std::vector<Entity> visited;
	reg.Query<CompA, CompB>([&](Entity ent, CompA&, CompB&) { visited.push_back(ent); });

	REQUIRE(visited == std::vector<Entity>{ live });
}

TEST_CASE("Query finds the same entities whichever component is rarer or listed first", "[Query]") {
	Registry reg = MakeRegistry();

	//Three entities hold A, but only the last holds B as well
	Entity both{};
	for (int i = 0; i < 3; i++) {
		both = reg.CreateEntity();
		reg.AddComponentToEntity<CompA>(both, i);
	}
	reg.AddComponentToEntity<CompB>(both, 9);

	std::vector<Entity> commonFirst;
	reg.Query<CompA, CompB>([&](Entity ent, CompA&, CompB&) { commonFirst.push_back(ent); });

	std::vector<Entity> rareFirst;
	reg.Query<CompB, CompA>([&](Entity ent, CompB&, CompA&) { rareFirst.push_back(ent); });

	REQUIRE(commonFirst == std::vector<Entity>{ both });
	REQUIRE(rareFirst == std::vector<Entity>{ both });
}

TEST_CASE("Query gives direct access/reference to the stored components, not copies", "[Query]") {
	Registry reg = MakeRegistry();

	Entity first = reg.CreateEntity();
	Entity second = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(first, 1);
	reg.AddComponentToEntity<CompA>(second, 2);

	reg.Query<CompA>([](Entity, CompA& a) { a.val *= 10; });

	REQUIRE(reg.GetEntityComponent<CompA>(first).val == 10);
	REQUIRE(reg.GetEntityComponent<CompA>(second).val == 20);
}

TEST_CASE("Query visits nothing when no entity holds every requested component", "[Query]") {
	Registry reg = MakeRegistry();

	Entity onlyA = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(onlyA, 1);

	int visits = 0;
	reg.Query<CompA, CompB>([&](Entity, CompA&, CompB&) { ++visits; });

	REQUIRE(visits == 0);
}

TEST_CASE("Destroying each entity as a query visits it skips nobody", "[Query]") {
	Registry reg = MakeRegistry();

	std::vector<Entity> created;
	for (int i = 0; i < 4; i++) {
		created.push_back(reg.CreateEntity());
		reg.AddComponentToEntity<CompA>(created.back(), i);
		reg.AddComponentToEntity<CompB>(created.back(), i);
	}

	std::vector<Entity> visited;
	reg.Query<CompA, CompB>([&](Entity ent, CompA&, CompB&) {
		visited.push_back(ent);
		reg.DestroyEntity(ent);
	});

	//Order-indenpendant compare, as order is not guaranteed
	REQUIRE(std::ranges::is_permutation(visited, created));

	//All of them are destroyed now, so the next query finds nobody, before or after reaping
	int visits = 0;
	reg.Query<CompA>([&](Entity, CompA&) { ++visits; });
	reg.ReapDestroyed();
	reg.Query<CompA>([&](Entity, CompA&) { ++visits; });
	REQUIRE(visits == 0);
}

TEST_CASE("Query skips an entity destroyed before the loop reaches it", "[Query]") {
	Registry reg = MakeRegistry();

	std::vector<Entity> created;
	for (int i = 0; i < 3; i++) {
		created.push_back(reg.CreateEntity());
		reg.AddComponentToEntity<CompA>(created.back(), i);
	}

	//Whichever entity is visited first destroys the other two, so this doesn't rely on the visiting order
	std::vector<Entity> visited;
	reg.Query<CompA>([&](Entity ent, CompA&) {
		visited.push_back(ent);
		for (Entity other : created) {
			if (!(other == ent)) reg.DestroyEntity(other);
		}
	});

	REQUIRE(visited.size() == 1);
	REQUIRE(reg.IsEntityLive(visited[0]));
}
