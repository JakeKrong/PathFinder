#include "engine/ecs/SystemList.h"

namespace engine {

	void SystemList::Update(Registry& reg, CommandBuffer& commands, float dt) {
		for (const Scope<ISystem>& system : m_Systems) {
			system->Update(reg, commands, dt);
		}
	}

}
