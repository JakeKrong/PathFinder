#pragma once

namespace engine {

	//Forward declarations
	class Registry;
	class CommandBuffer;

	class ISystem {
	public:
		virtual ~ISystem() = default;

		//Runs the system once per step. Queue changes to which components an entity holds in commands, rather than making them inside a query
		virtual void Update(Registry& reg, CommandBuffer& cmdBuffer, float deltaTime) = 0;
	};

}
