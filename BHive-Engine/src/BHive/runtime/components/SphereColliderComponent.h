#pragma once

#include "ColliderComponent.h"

namespace BHive
{
	struct BHIVE_API SphereColliderComponent : public ColliderComponent
	{
		float Radius = .5f;

		template <typename Ar>
		void Serialize(Ar &ar);

		void *GetGeometry() override;

		REFLECTABLEV(ColliderComponent)
	};

	REFLECT_EXTERN(SphereColliderComponent)
} // namespace BHive