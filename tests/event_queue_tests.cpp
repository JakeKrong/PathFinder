#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

#include "engine/ecs/CommandBuffer.h"
#include "engine/ecs/EventQueue.h"
#include "engine/ecs/ISystem.h"
#include "engine/ecs/Registry.h"
#include "engine/ecs/SystemList.h"

using namespace engine;

namespace {
	struct NumberEvent { int val = 0; };
	struct TextEvent { std::string text; };

	struct PublishSystem : public ISystem {
		void Update(Registry& reg, CommandBuffer&, float) override {
			reg.GetEventQueue().Publish(NumberEvent{ 67 });
		}
	};

	template<int ID>
	struct ReadSystem : public ISystem {
		void Update(Registry& reg, CommandBuffer&, float) override {
			seen.clear();
			for (const NumberEvent& event : reg.GetEventQueue().Get<NumberEvent>()) seen.push_back(event.val);
		}

		std::vector<int> seen;
	};
}

TEST_CASE("Events come back in the order they were published", "[EventQueue]") {
	EventQueue events;
	for (int i = 0; i < 100; i++) events.Publish(NumberEvent{ i }); //Enough to make the list grow

	const auto& numbers = events.Get<NumberEvent>();
	REQUIRE(numbers.size() == 100);
	for (int i = 0; i < 100; i++) REQUIRE(numbers[i].val == i);
}

TEST_CASE("Each event type only returns its own events", "[EventQueue]") {
	EventQueue events;
	events.Publish(NumberEvent{ 1 });
	events.Publish(TextEvent{ "noise" });
	events.Publish(NumberEvent{ 2 });

	const auto& numbers = events.Get<NumberEvent>();
	REQUIRE(numbers.size() == 2);
	REQUIRE(numbers[0].val == 1);
	REQUIRE(numbers[1].val == 2);

	const auto& texts = events.Get<TextEvent>();
	REQUIRE(texts.size() == 1);
	REQUIRE(texts[0].text == "noise");
}

TEST_CASE("Reading an event type nobody published gives an empty list", "[EventQueue]") {
	EventQueue events;
	REQUIRE(events.Get<NumberEvent>().empty());

	events.Publish(TextEvent{ "noise" });
	REQUIRE(events.Get<NumberEvent>().empty());
}

TEST_CASE("Reading events doesn't remove them", "[EventQueue]") {
	EventQueue events;
	events.Publish(NumberEvent{ 5 });

	REQUIRE(events.Get<NumberEvent>().size() == 1);
	REQUIRE(events.Get<NumberEvent>().size() == 1);
	REQUIRE(events.Get<NumberEvent>()[0].val == 5);
}

TEST_CASE("Clear empties every event type, and publishing still works after", "[EventQueue]") {
	EventQueue events;
	events.Publish(NumberEvent{ 1 });
	events.Publish(TextEvent{ "noise" });

	events.Clear();
	REQUIRE(events.Get<NumberEvent>().empty());
	REQUIRE(events.Get<TextEvent>().empty());

	events.Publish(NumberEvent{ 2 });
	REQUIRE(events.Get<NumberEvent>().size() == 1);
	REQUIRE(events.Get<NumberEvent>()[0].val == 2);
}

TEST_CASE("Publishing another event type while reading is safe", "[EventQueue]") {
	EventQueue events;
	for (int i = 0; i < 20; i++) events.Publish(NumberEvent{ i });

	int expected = 0;
	for (const NumberEvent& event : events.Get<NumberEvent>()) {
		events.Publish(TextEvent{ std::to_string(event.val) });
		REQUIRE(event.val == expected++); //Still readable after publishing
	}

	REQUIRE(events.Get<TextEvent>().size() == 20);
	REQUIRE(events.Get<TextEvent>()[19].text == "19");
}

TEST_CASE("Only systems after the publisher see its event", "[EventQueue]") {
	Registry reg;
	CommandBuffer commands;
	SystemList systems;

	auto& before = systems.Register<ReadSystem<0>>();
	systems.Register<PublishSystem>();
	auto& after = systems.Register<ReadSystem<1>>();

	//The second step gives the same result, as the first one's event was cleared
	for (int step = 0; step < 2; step++) {
		systems.Update(reg, commands, 0.f);
		reg.GetEventQueue().Clear();

		REQUIRE(before.seen.empty());
		REQUIRE(after.seen == std::vector<int>{ 67 });
	}
}

TEST_CASE("Resetting the registry drops its events", "[EventQueue]") {
	Registry reg;
	reg.GetEventQueue().Publish(NumberEvent{ 1 });
	REQUIRE(reg.GetEventQueue().Get<NumberEvent>().size() == 1);

	reg.ResetManagers();
	REQUIRE(reg.GetEventQueue().Get<NumberEvent>().empty());
}
