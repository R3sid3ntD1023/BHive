#pragma once

#include "runtime/Component.h"
#include "core/UUID.h"

namespace BHive
{
	struct BHIVE_API TagComponent : public Component
	{
		TagComponent() = default;
		TagComponent(const TagComponent &) = default;

		std::string Name = "New Object";

		uint16_t Group = 0;

		const UUID &GetID() const { return mID; }

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(mID), MAKE_NVP(Name), MAKE_NVP(Group));
		}

		REFLECTABLEV(Component)

	private:
		UUID mID;
	};

	REFLECT_EXTERN(TagComponent)
} // namespace BHive