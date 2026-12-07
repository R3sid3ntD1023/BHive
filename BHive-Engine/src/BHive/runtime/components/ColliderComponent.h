#pragma once

#include "core/EnumAsByte.h"
#include "core/delegates/EventDelegate.h"
#include "core/math/boundingbox/AABB.h"
#include "gfx/Color.h"
#include "physics/CollisionChannel.h"
#include "physics/PhysicsMaterial.h"
#include "runtime/Component.h"

namespace BHive
{
	DECLARE_EVENT(OnCollison, struct ColliderComponent *, GameObject *);
	DECLARE_EVENT(OnTrigger, struct ColliderComponent *, GameObject *);
	DECLARE_EVENT(OnHit, const glm::vec3 &, const glm::vec3 &, float);

	struct BHIVE_API ColliderComponent : public Component
	{
		ColliderComponent() = default;
		ColliderComponent(const ColliderComponent &other) = default;

		bool CollisionEnabled{true};

		glm::vec3 Offset{0.0f};

		FColor Color{0xffff00ff};

		bool IsTrigger = false;

		ECollisionChannel CollisionChannel = CollisionChannel_0;

		TEnumAsByte<ECollisionChannel> CollisionChannelMasks = CollisionChannel_All;

		AssetHandle<PhysicsMaterial> PhysicsMaterial;

		OnCollisonEvent OnCollisionEnter;

		OnCollisonEvent OnCollisionExit;

		OnCollisonEvent OnCollisionStay;

		OnTriggerEvent OnTriggerEnter;

		OnTriggerEvent OnTriggerExit;

		OnTriggerEvent OnTriggerStay;

		OnHitEvent OnRaycastHit;

		void Begin() override;

		void End() override;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(CollisionEnabled), MAKE_NVP(Offset), MAKE_NVP(Color), MAKE_NVP(IsTrigger), MAKE_NVP(CollisionChannel), MAKE_NVP(CollisionChannelMasks), MAKE_NVP(PhysicsMaterial));
		}

		void CreateCollsionShape(void *rb, const FTransform &transform);

		void ReleaseCollisionShape(void *rb);

		virtual void *GetGeometry() = 0;

		virtual bool IsPhysicsVisualizationEnabled() const { return true; }

	protected:
		// void *mCollider = nullptr;
		void *mCollisionShape = nullptr;
		void *mShapeMaterial = nullptr;

		REFLECTABLEV(Component)
	};

	REFLECT_EXTERN(ColliderComponent)

} // namespace BHive