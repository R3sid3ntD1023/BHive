#pragma once

#include "DinoIsland_Export.h"
#include "runtime/GameObject.h"

using namespace BHive;

namespace DinoIsland
{
	class DINOISLAND_API Dinosaur : public GameObject
	{
	public:
		Dinosaur();
		~Dinosaur();
	};
} // namespace DinoIsland