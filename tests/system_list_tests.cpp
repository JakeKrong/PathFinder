#include <catch2/catch_test_macros.hpp>
#include <utility>
#include <vector>

#include "engine/ecs/CommandBuffer.h"
#include "engine/ecs/ISystem.h"
#include "engine/ecs/Registry.h"
#include "engine/ecs/SystemList.h"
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

	//Writes its ID to the log on every update. Each ID is a separate system type, like real systems are
	template<int ID>
	struct LogSystem : public ISystem {
		explicit LogSystem(std::vector<int>& log) : m_Log(log) {}
		void Update(Registry&, CommandBuffer&, float) override { m_Log.push_back(ID); }

		std::vector<int>& m_Log;
	};

	struct AddOneSystem : public ISystem {
		void Update(Registry& reg, CommandBuffer&, float) override {
			reg.Query<CompA>([](Entity, CompA& a) { a.val += 1; });
		}
	};

	struct DoubleSystem : public ISystem {
		void Update(Registry& reg, CommandBuffer&, float) override {
			reg.Query<CompA>([](Entity, CompA& a) { a.val *= 2; });
		}
	};

	//Queues a CompB for every entity holding a CompA
	struct QueueAddSystem : public ISystem {
		void Update(Registry& reg, CommandBuffer& commands, float) override {
			reg.Query<CompA>([&](Entity ent, CompA&) { commands.AddComponent(ent, CompB{ 1 }); });
		}
	};

	//Remembers how many CompB it saw, and the time step it was given
	struct WatchSystem : public ISystem {
		void Update(Registry& reg, CommandBuffer&, float dt) override {
			++updates;
			lastDt = dt;
			seen = 0;
			reg.Query<CompB>([&](Entity, CompB&) { ++seen; });
		}

		int updates = 0;
		int seen = 0;
		float lastDt = 0.f;
	};
}

TEST_CASE("Systems run in the order they were registered on every update", "[SystemList]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	SystemList systems;
	std::vector<int> log;

	systems.Register<LogSystem<3>>(log);
	systems.Register<LogSystem<0>>(log);
	systems.Register<LogSystem<4>>(log);
	systems.Register<LogSystem<1>>(log);
	systems.Register<LogSystem<2>>(log);

	systems.Update(reg, commands, 0.f);
	REQUIRE(log == std::vector<int>{ 3, 0, 4, 1, 2 });

	systems.Update(reg, commands, 0.f);
	REQUIRE(log == std::vector<int>{ 3, 0, 4, 1, 2, 3, 0, 4, 1, 2 });
}

TEST_CASE("A system sees the values changed by the systems before it", "[SystemList]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	SystemList systems;
	Entity ent = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(ent, 5);

	systems.Register<AddOneSystem>();
	systems.Register<DoubleSystem>();
	systems.Update(reg, commands, 0.f);

	REQUIRE(reg.GetEntityComponent<CompA>(ent).val == 12); //(5 + 1) * 2, the other order gives 11
}

TEST_CASE("Later systems only see a queued command after it is applied", "[SystemList]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	SystemList systems;
	Entity ent = reg.CreateEntity();
	reg.AddComponentToEntity<CompA>(ent, 1);

	systems.Register<QueueAddSystem>();
	WatchSystem& watch = systems.Register<WatchSystem>();

	systems.Update(reg, commands, 0.f);
	REQUIRE(watch.updates == 1);
	REQUIRE(watch.seen == 0);

	commands.Apply(reg);
	systems.Update(reg, commands, 0.f);
	REQUIRE(watch.updates == 2);
	REQUIRE(watch.seen == 1);
}

TEST_CASE("Systems are given the time step", "[SystemList]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	SystemList systems;
	WatchSystem& watch = systems.Register<WatchSystem>();

	systems.Update(reg, commands, 0.25f);
	REQUIRE(watch.lastDt == 0.25f);

	systems.Update(reg, commands, 0.5f);
	REQUIRE(watch.lastDt == 0.5f);
}

TEST_CASE("A registered system's reference stays valid after registering more", "[SystemList]") {
	Registry reg = MakeRegistry();
	CommandBuffer commands;
	SystemList systems;
	std::vector<int> log;

	WatchSystem& watch = systems.Register<WatchSystem>();

	//Registers LogSystem<0> to LogSystem<49>, enough to make the list grow. Each is its own type, as a system can only be registered once
	[&]<int... IDs>(std::integer_sequence<int, IDs...>) {
		(systems.Register<LogSystem<IDs>>(log), ...);
	}(std::make_integer_sequence<int, 50>{});

	systems.Update(reg, commands, 0.f);
	REQUIRE(log.size() == 50);
	REQUIRE(watch.updates == 1);
}
