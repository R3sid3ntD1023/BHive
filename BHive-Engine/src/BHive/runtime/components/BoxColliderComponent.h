#pragma once

#include "ColliderComponent.h"

namespace BHive
{
	struct BHIVE_API BoxColliderComponent : public ColliderComponent
	{

		glm::vec3 Extents{0.5f};

		template <typename Ar>
		void Serialize(Ar &ar);

		virtual AABB GetBoundingBox() const { return FBox{{}, Extents}; }

		void *GetGeometry() override;

		REFLECTABLEV(ColliderComponent)
	};

	REFLECT_EXTERN(BoxColliderComponent)

} // namespace BHive