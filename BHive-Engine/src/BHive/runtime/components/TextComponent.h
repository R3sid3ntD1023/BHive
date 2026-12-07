#pragma once

#include "runtime/Component.h"
#include "gfx/renderers/QuadRenderer.h"

namespace BHive
{
	struct BHIVE_API TextComponent : public Component
	{
		float Size = 10.f;

		FTextParams Params{};

		std::string Text;

		template <typename Ar>
		void Serialize(Ar &ar);

		REFLECTABLEV(Component)
	};

	REFLECT_EXTERN(TextComponent)
} // namespace BHive