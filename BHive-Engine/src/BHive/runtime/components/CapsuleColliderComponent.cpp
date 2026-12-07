#include "CapsuleColliderComponent.h"
#include "runtime/GameObject.h"
#include <physx/PxPhysicsAPI.h>

namespace BHive
{
	template <typename Ar>
	void CapsuleColliderComponent::Serialize(Ar &ar)
	{
		ColliderComponent::Serialize(ar);
		ar(MAKE_NVP(Radius), MAKE_NVP(HalfHeight));
	}
	void *CapsuleColliderComponent::GetGeometry()
	{
		auto scale = GetOwner()->GetWorldTransform().Scale;
		return new physx::PxCapsuleGeometry(Radius * glm::max(scale.x, scale.z), HalfHeight * scale.y);
	}

	REFLECT(CapsuleColliderComponent)
	{
		BEGIN_REFLECT(CapsuleColliderComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Radius)(META_DATA(EPropertyMetaData_Default, .5f))
			REFLECT_PROPERTY(HalfHeight)(META_DATA(EPropertyMetaData_Default, 1.0f)) COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::CapsuleColliderComponent)