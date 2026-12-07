#pragma once

#include "core/Core.h"
#include "core/EnumAsByte.h"
#include "core/math/Math.h"
#include "physics/LockAxis.h"
#include "runtime/Component.h"

namespace BHive
{

	enum class EBodyType : uint8_t
	{
		Static,
		Kinematic,
		Dynamic
	};

	struct BHIVE_API PhysicsSettings
	{
		bool PhysicsEnabled{true};

		EBodyType BodyType = EBodyType::Static;

		TEnumAsByte<ELockAxis> LinearLockAxis = NoAxis;

		TEnumAsByte<ELockAxis> AngularLockAxis = NoAxis;

		float Mass = 1.0f;

		float LinearDamping = 0.0f;

		float AngularDamping = 0.0f;

		bool GravityEnabled = true;

		glm::vec3 InitialVelocity = {0.f, 0.f, 0.f};

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP(PhysicsEnabled), MAKE_NVP(BodyType), MAKE_NVP(Mass), MAKE_NVP(LinearDamping), MAKE_NVP(AngularDamping), MAKE_NVP(GravityEnabled), MAKE_NVP(InitialVelocity), MAKE_NVP(LinearLockAxis), MAKE_NVP(AngularLockAxis));
		}
	};

	struct BHIVE_API PhysicsComponent : public Component, public ITickable
	{
		PhysicsComponent() = default;
		PhysicsComponent(const PhysicsComponent &) = default;

		PhysicsSettings Settings;

		void Update(float) override;

		void ApplyForce(const glm::vec3 &force);

		void SetBodyType(EBodyType type);

		void SetVelocity(const glm::vec3 &velocity);

		void SetVelocity(float x, float z);

		void SetRotation(const glm::vec3 &rotation);

		void SetGravityEnabled(bool enabled);

		glm::vec3 GetVelocity() const;

		void SetRigidBody(void *rigidbody);

		void *GetRigidBody() { return mRigidBodyInstance; }

		EBodyType GetBodyType() const;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(Settings));
		}

		REFLECTABLEV(Component, ITickable)

	private:
		void *mRigidBodyInstance = nullptr;
	};

	REFLECT_EXTERN(PhysicsComponent)
} // namespace BHive