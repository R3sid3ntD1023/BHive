#pragma once

#include "core/UUID.h"

namespace BHive
{
	struct NoiseEvent
	{
		uint64_t ID = 0;
		glm::vec3 Position{0.0f};
		float Radius = 0.0f;
		UUID Source{NullID};
		float RemainingLifetime = 0.0f;
	};
} // namespace BHive
