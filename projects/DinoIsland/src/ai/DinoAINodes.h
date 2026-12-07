#pragma once

#include "DinoIsland_Export.h"
#include "ai/Nodes.h"
#include "runtime/Component.h"
#include "runtime/ITickable.h"
#include "core/UUID.h"

namespace DinoIsland
{
	struct DINOISLAND_API DinoComponent : public BHive::Component, public BHive::ITickable
	{
		std::string Kind = "Dinosaur";
		std::string State = "Idle";
		float Health = 100.0f;
		float MaxHealth = 100.0f;
		float Speed = 10.0f;
		float Damage = 10.0f;
		float AttackRange = 5.0f;
		float CollisionRadius = 0.8f;
		float Hunger = 0.0f;
		float HungerRate = 1.0f / 70.0f;
		float ForageHunger = 0.45f;
		float RestHealthFraction = 0.45f;
		float HealedHealthFraction = 0.8f;
		float FoodFullness = 1.0f;
		float AttackCooldown = 0.0f;
		float HurtTimer = 0.0f;
		float FleeTimer = 0.0f;
		float HuntTimer = 0.0f;
		float HuntRepickTimer = 0.0f;
		float AlertTimer = 0.0f;
		float SleepTimer = 0.0f;
		float AwakeTimer = 0.0f;
		float AwakeLimit = 90.0f;
		bool Alerted = false;
		bool Fleeing = false;
		bool Sleeping = false;
		bool Resting = false;
		bool Threatened = false;
		bool PreyCalled = false;
		bool PackRoaming = false;
		bool TargetVisible = true;
		bool WasAlerted = false;
		BHive::UUID TargetID{BHive::NullID};
		BHive::UUID PreyID{BHive::NullID};
		BHive::UUID LeaderID{BHive::NullID};
		BHive::UUID RexID{BHive::NullID};
		BHive::UUID AttackerID{BHive::NullID};
		BHive::UUID ClaimedFoodID{BHive::NullID};
		BHive::UUID ClaimedBy{BHive::NullID};
		glm::vec3 LastKnownPosition{0.0f};
		glm::vec3 AttackerPosition{0.0f};
		glm::vec3 HuntCenter{0.0f};

		void Update(float dt) override;
		void OnDamaged(float amount, const glm::vec3 &attackerPosition);

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(Kind), MAKE_NVP(State), MAKE_NVP(Health), MAKE_NVP(MaxHealth), MAKE_NVP(Speed), MAKE_NVP(Damage), MAKE_NVP(AttackRange), MAKE_NVP(CollisionRadius),
			   MAKE_NVP(Hunger), MAKE_NVP(HungerRate), MAKE_NVP(ForageHunger), MAKE_NVP(RestHealthFraction), MAKE_NVP(HealedHealthFraction), MAKE_NVP(FoodFullness),
			   MAKE_NVP(AttackCooldown), MAKE_NVP(HurtTimer), MAKE_NVP(FleeTimer), MAKE_NVP(HuntTimer), MAKE_NVP(HuntRepickTimer), MAKE_NVP(AlertTimer),
			   MAKE_NVP(SleepTimer), MAKE_NVP(AwakeTimer), MAKE_NVP(AwakeLimit), MAKE_NVP(Alerted), MAKE_NVP(Fleeing), MAKE_NVP(Sleeping), MAKE_NVP(Resting),
			   MAKE_NVP(Threatened), MAKE_NVP(PreyCalled), MAKE_NVP(PackRoaming), MAKE_NVP(TargetVisible), MAKE_NVP(WasAlerted),
			   MAKE_NVP(TargetID), MAKE_NVP(PreyID), MAKE_NVP(LeaderID), MAKE_NVP(RexID), MAKE_NVP(AttackerID), MAKE_NVP(ClaimedFoodID), MAKE_NVP(ClaimedBy),
			   MAKE_NVP(LastKnownPosition), MAKE_NVP(AttackerPosition), MAKE_NVP(HuntCenter));
		}

		REFLECTABLEV(BHive::Component, BHive::ITickable)
	};

	class DINOISLAND_API DinoActionNode : public BHive::Action
	{
	public:
		Node::State GetAction(BHive::AIContext &ctx) override;
		void Serialize(const BHive::SerializedProperties &props) override;

		float Radius = 40.0f;
		float Range = 0.0f;
		std::string TargetKey;

		REFLECTABLEV(BHive::Action)

	private:
		bool mLoggedMissingAgent = false;
	};

	class DINOISLAND_API DinoConditionNode : public BHive::Conditional
	{
	public:
		bool GetConditional(BHive::AIContext &ctx) override;
		void Serialize(const BHive::SerializedProperties &props) override;

		float Range = 0.0f;
		bool RequirePreyCalled = false;
		std::string Key = "target";

		REFLECTABLEV(BHive::Conditional)

	private:
		bool mLoggedMissingAgent = false;
	};

	class DINOISLAND_API DinoMoveTo : public BHive::MoveTo
	{
	public:
		void OnStart(BHive::AIContext &ctx) override;
		Node::State OnExecute(BHive::AIContext &ctx) override;
		void Serialize(const BHive::SerializedProperties &props) override;

		float SpeedScale = 1.0f;

		REFLECTABLEV(BHive::MoveTo)

	private:
		bool mLoggedMissingAgent = false;
	};

	class DINOISLAND_API DinoFindFood : public BHive::Node
	{
	public:
		Node::State OnExecute(BHive::AIContext &ctx) override;
		void Serialize(const BHive::SerializedProperties &props) override;

		std::string LocationKey = "foodTarget";
		std::string DataKey = "foodPlant";
		float Radius = 90.0f;
		float FailCooldown = 4.0f;

		REFLECTABLEV(BHive::Node)

	private:
		float mCooldown = 0.0f;
		bool mLoggedMissingAgent = false;
	};
} // namespace DinoIsland
