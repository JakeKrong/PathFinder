#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <vector>

#include "engine/ecs/CommandBuffer.h"
#include "engine/ecs/Registry.h"
#include "engine/ecs/Types.h"

using namespace engine;

namespace {
	struct CompA { int val = 0; };
	struct CompB { std::vector<int> vals; };

	Registry MakeRegistry() {
		Registry reg;
		reg.RegisterComponent<CompA>();
		reg.RegisterComponent<CompB>();
		return reg;
	}
}

TEST_CASE("A queued add does nothing until it is applied", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity ent = reg.CreateEntity();

	{
		CompB comp{ { 1, 2, 3 } };
		commands.AddComponent(ent, comp);
		comp.vals.clear(); //The command keeps its own copy, so this must not affect it
	}
	REQUIRE_FALSE(reg.EntityHasComponent<CompB>(ent));

	commands.Apply(reg);
	REQUIRE(reg.EntityHasComponent<CompB>(ent));
	REQUIRE(reg.GetEntityComponent<CompB>(ent).vals == std::vector<int>{ 1, 2, 3 });
}

TEST_CASE("A queued remove does nothing until it is applied", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity ent = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(ent, 1);

	commands.RemoveComponent<CompA>(ent);
	REQUIRE(reg.EntityHasComponent<CompA>(ent));

	commands.Apply(reg);
	REQUIRE_FALSE(reg.EntityHasComponent<CompA>(ent));
}

TEST_CASE("Commands are applied in the order they were queued", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity addedLast = reg.CreateEntity();
	Entity removedLast = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(addedLast, 1);

	commands.RemoveComponent<CompA>(addedLast);
	commands.AddComponent(addedLast, CompA{ 2 });

	commands.AddComponent(removedLast, CompA{ 3 });
	commands.RemoveComponent<CompA>(removedLast);

	commands.Apply(reg);

	REQUIRE(reg.EntityHasComponent<CompA>(addedLast));
	REQUIRE(reg.GetEntityComponent<CompA>(addedLast).val == 2);
	REQUIRE_FALSE(reg.EntityHasComponent<CompA>(removedLast));
}

TEST_CASE("Commands for an entity destroyed before they are applied do nothing", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity destroyed = reg.CreateEntity();
	Entity live = reg.CreateEntity();
	reg.AddComponentToEntity<CompB>(destroyed);

	commands.AddComponent(destroyed, CompA{ 1 });
	commands.RemoveComponent<CompB>(destroyed);
	commands.AddComponent(live, CompA{ 2 });
	reg.DestroyEntity(destroyed);
	commands.Apply(reg);

	//Only the live entity's command went through
	auto all = reg.GetAllComponents<CompA>();
	REQUIRE(all.size() == 1);
	REQUIRE(all[0].first == live);
	REQUIRE(reg.GetAllComponents<CompB>().empty());
}

TEST_CASE("Commands for a stale handle don't affect the entity that reused its index", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;

	Entity stale = reg.CreateEntity();
	commands.AddComponent(stale, CompA{ 1 });
	commands.RemoveComponent<CompB>(stale);

	reg.DestroyEntity(stale);
	reg.ReapDestroyed();
	Entity reused = reg.CreateEntity();
	REQUIRE(reused.index == stale.index);
	reg.AddComponentToEntity<CompB>(reused);

	Entity other = reg.CreateEntity();
	commands.AddComponent(other, CompA{ 2 });
	commands.Apply(reg);

	REQUIRE_FALSE(reg.EntityHasComponent<CompA>(reused));
	REQUIRE(reg.EntityHasComponent<CompB>(reused));
	REQUIRE(reg.EntityHasComponent<CompA>(other)); //The other command still went through
}

TEST_CASE("Queuing the same remove twice is harmless", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity ent = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(ent, 1);

	commands.RemoveComponent<CompA>(ent);
	commands.RemoveComponent<CompA>(ent);
	commands.Apply(reg);

	REQUIRE(reg.IsEntityLive(ent));
	REQUIRE_FALSE(reg.EntityHasComponent<CompA>(ent));
}

TEST_CASE("Apply reaps the destroyed entities", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity ent = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(ent, 1);

	reg.DestroyEntity(ent);
	REQUIRE(reg.GetAllComponents<CompA>().size() == 1);

	commands.Apply(reg);
	REQUIRE(reg.GetAllComponents<CompA>().empty());
}

TEST_CASE("Applying again doesn't repeat earlier commands", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity ent = reg.CreateEntity();

	commands.AddComponent(ent, CompA{ 1 });
	commands.Apply(reg);
	REQUIRE(reg.EntityHasComponent<CompA>(ent));

	reg.RemoveComponentFromEntity<CompA>(ent);
	commands.Apply(reg);
	REQUIRE_FALSE(reg.EntityHasComponent<CompA>(ent));
}

TEST_CASE("Cleared commands never reach a new entity after the registry is reset", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	Entity old = reg.CreateEntity();
	commands.AddComponent(old, CompA{ 1 });

	reg.ResetManagers();
	commands.Clear();

	reg.RegisterComponent<CompA>();
	Entity fresh = reg.CreateEntity();
	REQUIRE(fresh == old); //Generations started over, so the old handle matches the new entity

	commands.Apply(reg);
	REQUIRE_FALSE(reg.EntityHasComponent<CompA>(fresh));

	//The buffer still works after being cleared
	commands.AddComponent(fresh, CompA{ 2 });
	commands.Apply(reg);
	REQUIRE(reg.EntityHasComponent<CompA>(fresh));
}

TEST_CASE("Queuing adds and removes during a query skips nobody", "[CommandBuffer]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;

	std::vector<Entity> created;
	for (int i = 0; i < 4; i++) {
		created.push_back(reg.CreateEntity());
		reg.AddComponentToEntity<CompA>(created.back(), i);
	}

	std::vector<Entity> visited;
	reg.Query<CompA>([&](Entity ent, CompA& a) {
		visited.push_back(ent);
		commands.RemoveComponent<CompA>(ent);
		commands.AddComponent(ent, CompB{ { a.val } });
	});
	REQUIRE(std::ranges::is_permutation(visited, created));

	commands.Apply(reg);
	for (int i = 0; i < 4; i++) {
		REQUIRE_FALSE(reg.EntityHasComponent<CompA>(created[i]));
		REQUIRE(reg.EntityHasComponent<CompB>(created[i]));
		REQUIRE(reg.GetEntityComponent<CompB>(created[i]).vals == std::vector<int>{ i });
	}
}
