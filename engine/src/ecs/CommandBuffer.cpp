#include "engine/ecs/CommandBuffer.h"

namespace engine {

	void CommandBuffer::Apply(Registry& reg) {
		for (const auto& command : m_Commands) {
			command(reg);
		}

		reg.ReapDestroyed();
		m_Commands.clear();
	}

	void CommandBuffer::Clear() {
		m_Commands.clear();
	}

}
