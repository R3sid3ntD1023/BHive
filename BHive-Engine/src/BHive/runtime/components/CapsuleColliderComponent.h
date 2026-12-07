#pragma once

#include "ColliderComponent.h"

namespace BHive
{
	struct BHIVE_API CapsuleColliderComponent : public ColliderComponent
	{
		float Radius = .5f;
		float HalfHeight = 1.f;

		template <typename Ar>
		void Serialize(Ar &ar);

		virtual AABB GetBoundingBox() const { return FBox(); }

		void *GetGeometry() override;

		REFLECTABLEV(ColliderComponent)
	};

	REFLECT_EXTERN(CapsuleColliderComponent)
} // namespace BHive