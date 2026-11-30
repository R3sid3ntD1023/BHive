#pragma once

#include "Blackboard.h"

namespace BHive
{
	class GameObject;

	struct AIContext
	{
		float deltaTime;
		GameObject *self;
		Blackboard blackboard;
	};
} // namespace BHive