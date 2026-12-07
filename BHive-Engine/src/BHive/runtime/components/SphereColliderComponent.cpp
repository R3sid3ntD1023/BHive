#include "SphereColliderComponent.h"
#include "runtime/GameObject.h"
#include <physx/PxPhysicsAPI.h>

namespace BHive
{
	template <typename Ar>
	void SphereColliderComponent::Serialize(Ar &ar)
	{
		ColliderComponent::Serialize(ar);
		ar(MAKE_NVP(Radius));
	}

	void *SphereColliderComponent::GetGeometry()
	{
		auto scale = GetOwner()->GetWorldTransform().Scale;
		return new physx::PxSphereGeometry(Radius * glm::compMax(scale));
	}

	REFLECT(SphereColliderComponent)
	{
		BEGIN_REFLECT(SphereColliderComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() COMPONENT_IMPL()
			REFLECT_PROPERTY(Radius)(META_DATA(EPropertyMetaData_Default, .5f));
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::SphereColliderComponent)