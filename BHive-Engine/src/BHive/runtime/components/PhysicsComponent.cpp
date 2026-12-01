#include "PhysicsComponent.h"
#include "physics/PhysicsUtils.h"
#include "runtime/GameObject.h"

namespace BHive
{
	void PhysicsComponent::Update(float)
	{
		if (!Settings.PhysicsEnabled)
			return;

		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			auto object = GetOwner();
			auto t = object->GetWorldTransform();

			auto global_pose = rb->getGlobalPose();
			auto global = PhysicsUtils::Convert(global_pose);
			global.Scale = t.Scale;

			object->SetWorldTransform(global);
		}
	}

	void PhysicsComponent::SetGravityEnabled(bool enabled)
	{
		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			rb->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, enabled);
		}

		Settings.GravityEnabled = enabled;
	}

	void PhysicsComponent::ApplyForce(const glm::vec3 &force)
	{
		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			rb->addForce({force.x, force.y, force.z});
		}
	}

	void PhysicsComponent::SetBodyType(EBodyType type)
	{
	}

	void PhysicsComponent::SetVelocity(const glm::vec3 &velocity)
	{
		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			rb->setLinearVelocity({velocity.x, velocity.y, velocity.z});
		}
	}

	void PhysicsComponent::SetVelocity(float x, float z)
	{

		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			auto y = GetVelocity().y;
			rb->setLinearVelocity({x, y, z});
		}
	}

	void PhysicsComponent::SetRotation(const glm::vec3 &rotation)
	{
		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			auto transform = GetOwner()->GetWorldTransform();
			transform.Rotation = rotation;
			auto pose = rb->getGlobalPose();
			pose.q = PhysicsUtils::Convert(transform).q;
			rb->setGlobalPose(pose);
		}
	}

	glm::vec3 PhysicsComponent::GetVelocity() const
	{
		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			auto vel = rb->getLinearVelocity();
			return {vel.x, vel.y, vel.z};
		}

		return {};
	}

	void PhysicsComponent::SetRigidBody(void *rigidbody)
	{
		mRigidBodyInstance = rigidbody;
	}

	EBodyType PhysicsComponent::GetBodyType() const
	{
		if (auto rb = Cast<physx::PxRigidDynamic>(mRigidBodyInstance))
		{
			return (EBodyType)rb->getType();
		}

		return EBodyType::Static;
	}

	void PhysicsComponent::Save(cereal::BinaryOutputArchive &ar) const
	{
		ar(Settings);
	}

	void PhysicsComponent::Load(cereal::BinaryInputArchive &ar)
	{
		ar(Settings);
	}

	REFLECT(PhysicsSettings)
	{
		{
			BEGIN_REFLECT_ENUM(ELockAxis)
			(ENUM_VALUE(NoAxis), ENUM_VALUE(AxisX), ENUM_VALUE(AxisY), ENUM_VALUE(AxisZ));
		}
		{
			BEGIN_REFLECT_ENUM(EBodyType)
			(ENUM_VALUE(Static), ENUM_VALUE(Kinematic), ENUM_VALUE(Dynamic));
		}
		{
			BEGIN_REFLECT(PhysicsSettings)
			REFLECT_PROPERTY(PhysicsEnabled)
			REFLECT_PROPERTY(BodyType)
			REFLECT_PROPERTY(Mass)
			REFLECT_PROPERTY(AngularDamping)
			REFLECT_PROPERTY(LinearDamping)
			REFLECT_PROPERTY(LinearLockAxis)
			REFLECT_PROPERTY(AngularLockAxis)
			REFLECT_PROPERTY(GravityEnabled);
		}
	}

	REFLECT(PhysicsComponent)
	{
		BEGIN_REFLECT(PhysicsComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Settings) COMPONENT_IMPL();
	}
} // namespace BHive