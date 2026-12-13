#include "DinoAINodes.h"

#include "ai/AIContext.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"
#include "runtime/components/AIPerceptionComponent.h"
#include "runtime/components/PhysicsComponent.h"
#include "components/HealthComponent.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>

namespace DinoIsland
{
	namespace
	{
		using AgentList = std::initializer_list<std::string_view>;

		DinoComponent *GetAgent(BHive::GameObject *object)
		{
			return object && object->HasComponent<DinoComponent>() ? object->GetComponent<DinoComponent>() : nullptr;
		}

		glm::vec3 Position(const BHive::GameObject *object)
		{
			return object->GetWorldTransform().Translation;
		}

		float FlatDistance(const glm::vec3 &a, const glm::vec3 &b)
		{
			return glm::length(glm::vec2(a.x - b.x, a.z - b.z));
		}

		BHive::GameObject *FindByID(BHive::World *world, const BHive::UUID &id)
		{
			if (!world || !id)
				return nullptr;
			auto object = world->GetGameObject(id);
			return object.get();
		}

		BHive::GameObject *FindNearest(BHive::GameObject *self, AgentList kinds, float range)
		{
			if (!self || !self->GetWorld())
				return nullptr;

			BHive::GameObject *best = nullptr;
			float bestDistance = range;
			const glm::vec3 origin = Position(self);
			for (const auto &[id, object] : self->GetWorld()->GetGameObjects())
			{
				if (!object || object.get() == self)
					continue;
				auto *candidate = GetAgent(object.get());
				auto *health = object->GetComponent<HealthComponent>();
				if (!health)
					continue;

				if (!candidate || !health->IsAlive() || std::find(kinds.begin(), kinds.end(), candidate->Kind) == kinds.end())
					continue;

				const float distance = FlatDistance(origin, Position(object.get()));
				if (distance < bestDistance)
				{
					bestDistance = distance;
					best = object.get();
				}
			}
			return best;
		}

		int CountNear(BHive::GameObject *self, AgentList kinds, float range, bool packOnly = false, float minimumHealth = 0.0f)
		{
			if (!self || !self->GetWorld())
				return 0;

			int count = 0;
			const glm::vec3 origin = Position(self);
			for (const auto &[id, object] : self->GetWorld()->GetGameObjects())
			{
				if (!object || object.get() == self)
					continue;
				auto *candidate = GetAgent(object.get());
				auto *health = object->GetComponent<HealthComponent>();
				if (!health)
					continue;

				if (!candidate || !health->IsAlive() || std::find(kinds.begin(), kinds.end(), candidate->Kind) == kinds.end() || (packOnly && !candidate->PackRoaming))
					continue;
				const float fraction = health->GetRatio();
				if (fraction >= minimumHealth && FlatDistance(origin, Position(object.get())) < range)
					++count;
			}
			return count;
		}

		BHive::GameObject *FindTarget(BHive::AIContext &ctx, DinoComponent &agent)
		{
			if (auto *target = FindByID(ctx.self->GetWorld(), agent.TargetID))
				return target;
			if (ctx.self->HasComponent<BHive::AIPerceptionComponent>())
			{
				const auto &id = ctx.self->GetComponent<BHive::AIPerceptionComponent>()->TargetID;
				return FindByID(ctx.self->GetWorld(), id);
			}
			return nullptr;
		}

		void StopMoving(BHive::GameObject *object)
		{
			if (object && object->HasComponent<BHive::PhysicsComponent>())
				object->GetComponent<BHive::PhysicsComponent>()->SetVelocity(0.0f, 0.0f);
		}

		void FaceToward(BHive::GameObject *object, const glm::vec3 &direction)
		{
			if (!object || !object->HasComponent<BHive::PhysicsComponent>())
				return;
			glm::vec3 flat = direction;
			flat.y = 0.0f;
			if (glm::length(flat) > 1e-3f)
				object->GetComponent<BHive::PhysicsComponent>()->SetRotation({0.0f, glm::degrees(std::atan2(-flat.x, -flat.z)), 0.0f});
		}

		bool SetVector(BHive::AIContext &ctx, const std::string &key, const glm::vec3 &value)
		{
			if (key.empty() || !ctx.blackboard.Has<glm::vec3>(key))
				return false;
			ctx.blackboard.Set<glm::vec3>(key, value);
			return true;
		}

		bool GetVector(const BHive::AIContext &ctx, const std::string &key, glm::vec3 &value)
		{
			if (key.empty() || !ctx.blackboard.IsSet(key) || !ctx.blackboard.Has<glm::vec3>(key))
				return false;
			value = ctx.blackboard.Get<glm::vec3>(key);
			return true;
		}

		bool AttackTarget(DinoComponent &attacker, BHive::GameObject *target, float cooldown)
		{
			auto *victim = GetAgent(target);
			auto *health = target->GetComponent<HealthComponent>();

			if (!victim || !health || !health->IsAlive())
				return false;

			attacker.State = "Attacking";
			StopMoving(attacker.GetOwner());
			FaceToward(attacker.GetOwner(), Position(target) - Position(attacker.GetOwner()));
			if (attacker.AttackCooldown <= 0.0f)
			{
				victim->OnDamaged(attacker.Damage, Position(attacker.GetOwner()));
				attacker.AttackCooldown = cooldown;
			}
			return true;
		}

		bool PickReachablePoint(BHive::GameObject *self, const glm::vec3 &center, float radius, glm::vec3 &point)
		{
			if (!self || !self->GetWorld())
				return false;

			auto &grid = self->GetWorld()->GetNavigationSystem().GetGrid();
			static thread_local std::mt19937 randomEngine{std::random_device{}()};
			return grid.Width > 0 && grid.RandomReachablePoint(center, radius, 4.0f, randomEngine, point);
		}

		BHive::GameObject *ResolveFood(BHive::AIContext &ctx, DinoComponent &agent)
		{
			return FindByID(ctx.self->GetWorld(), agent.ClaimedFoodID);
		}

		bool IsThreatened(BHive::GameObject *self, DinoComponent &agent)
		{
			if (agent.Threatened || agent.HurtTimer > 0.0f)
				return true;

			const float range = agent.CollisionRadius > 1.2f ? 13.0f : 18.0f;
			return FindNearest(self, {"Dinosaur", "Carnivore"}, range) != nullptr;
		}
	} // namespace

	void DinoComponent::Update(float dt)
	{
		AttackCooldown = std::max(0.0f, AttackCooldown - dt);
		HurtTimer = std::max(0.0f, HurtTimer - dt);
		FleeTimer = std::max(0.0f, FleeTimer - dt);
		HuntTimer = std::max(0.0f, HuntTimer - dt);
		HuntRepickTimer = std::max(0.0f, HuntRepickTimer - dt);
		AlertTimer = std::max(0.0f, AlertTimer - dt);
		SleepTimer = std::max(0.0f, SleepTimer - dt);

		auto health = GetOwner()->GetComponent<HealthComponent>();

		if (Kind == "Herbivore")
			Hunger = std::min(1.0f, Hunger + HungerRate * dt);

		if (Sleeping)
			health->Heal(0.04f * dt);

		bool hasPerception = false;
		bool receivedStimulus = false;
		if (GetOwner() && GetOwner()->HasComponent<BHive::AIPerceptionComponent>())
		{
			hasPerception = true;
			const auto &perception = *GetOwner()->GetComponent<BHive::AIPerceptionComponent>();
			TargetVisible = false;
			for (const auto &stimulus : perception.GetStimuli())
			{
				if (stimulus.Strength <= 0.0f)
					continue;
				receivedStimulus = true;
				AlertTimer = std::max(AlertTimer, 3.0f);
				LastKnownPosition = stimulus.Position;
				if (stimulus.Source)
					TargetID = stimulus.Source;
				TargetVisible = TargetVisible || stimulus.Type == BHive::StimulusType::Sight;
			}

			if (perception.TargetID)
			{
				if (auto target = GetOwner()->GetWorld()->GetGameObject(perception.TargetID))
				{
					if (TargetVisible)
						LastKnownPosition = Position(target.get());
				}
			}
		}

		if (hasPerception && !receivedStimulus && AlertTimer <= 0.0f)
			TargetID = BHive::NullID;
		if (TargetID && GetOwner() && GetOwner()->GetWorld() && !GetOwner()->GetWorld()->GetGameObject(TargetID))
			TargetID = BHive::NullID;
		Alerted = AlertTimer > 0.0f || (!hasPerception && static_cast<bool>(TargetID));

		if (WasAlerted && !Alerted && Kind == "Dinosaur")
		{
			HuntTimer = 25.0f;
			HuntCenter = LastKnownPosition;
			HuntRepickTimer = 0.0f;
		}
		if (Alerted)
			HuntTimer = 0.0f;
		WasAlerted = Alerted;

		if (Kind == "Carnivore")
		{
			const float fraction = health->GetRatio();
			const int herd = CountNear(GetOwner(), {"Herbivore"}, 16.0f) + CountNear(GetOwner(), {"Dinosaur"}, 16.0f);
			if (HurtTimer > 0.0f && (fraction < 0.35f || (fraction < 0.7f && herd >= 2)))
				FleeTimer = 5.0f;
			if (FleeTimer > 0.0f && !Fleeing)
			{
				PreyID = BHive::NullID;
				PreyCalled = false;
			}
			Fleeing = FleeTimer > 0.0f;
		}
		else if (Kind == "Dinosaur")
		{
			const float fraction = health->GetRatio();
			auto *rex = FindNearest(GetOwner(), {"Carnivore"}, 30.0f);
			const int packSize = CountNear(GetOwner(), {"Dinosaur"}, 30.0f, true, 0.35f) + (PackRoaming ? 1 : 0);
			const bool packAttack = rex && fraction >= 0.35f && packSize >= 3;
			const bool threatenedByRex = rex && !packAttack;
			if (packAttack)
				RexID = rex->GetID();
			else
				RexID = BHive::NullID;
			if (threatenedByRex || (HurtTimer > 0.0f && fraction < 0.35f) || (fraction < 0.21f && Alerted))
			{
				FleeTimer = 4.0f;
				if (rex)
				{
					AttackerID = rex->GetID();
					AttackerPosition = Position(rex);
				}
			}
			if (FleeTimer > 0.0f && !Fleeing)
			{
				PreyID = BHive::NullID;
				PreyCalled = false;
			}
			Fleeing = FleeTimer > 0.0f;
		}
		else if (Kind == "Herbivore")
		{
			Fleeing = FleeTimer > 0.0f;
		}

		if ((Threatened || Fleeing || Sleeping || health->GetRatio() <= .03f) && ClaimedFoodID && GetOwner() && GetOwner()->GetWorld())
		{
			if (auto foodObject = GetOwner()->GetWorld()->GetGameObject(ClaimedFoodID))
			{
				if (auto *food = GetAgent(foodObject.get()); food && food->ClaimedBy == GetOwner()->GetID())
					food->ClaimedBy = BHive::NullID;
			}
			ClaimedFoodID = BHive::NullID;
		}
		if (!health->IsAlive())
		{
			State = "Dead";
		}
		else if (Sleeping && (Alerted || (SleepTimer <= 0.0f && health->GetHealth() > 0.0f && health->GetRatio() >= HealedHealthFraction)))
		{
			Sleeping = false;
			Resting = false;
			AwakeTimer = 0.0f;
			State = "Idle";
		}

		if ((Kind == "Carnivore" || Kind == "Dinosaur") && !Sleeping && !Alerted && !Fleeing && HurtTimer <= 0.0f && HuntTimer <= 0.0f && (State == "Idle" || State == "Wandering"))
		{
			AwakeTimer += dt;
			const float fraction = health->GetRatio();
			if (AwakeTimer > AwakeLimit || fraction < RestHealthFraction)
			{
				Sleeping = true;
				SleepTimer = 25.0f;
			}
		}
		if (TargetID && GetOwner() && GetOwner()->GetWorld())
		{
			if (auto target = GetOwner()->GetWorld()->GetGameObject(TargetID))
			{
				if (TargetVisible)
					LastKnownPosition = Position(target.get());
			}
			else
			{
				TargetID = BHive::NullID;
			}
		}
	}

	void DinoComponent::OnDamaged(float amount, const glm::vec3 &attackerPosition)
	{
		auto health = GetOwner()->GetComponent<HealthComponent>();

		if (!health || !health->IsAlive() || amount <= 0.0f)
			return;

		health->ApplyDamage(amount);
		HurtTimer = 5.0f;
		AttackerPosition = attackerPosition;
		AlertTimer = std::max(AlertTimer, 3.0f);
		Fleeing = health->GetRatio() < 0.35f;
		if (Fleeing)
			FleeTimer = 5.0f;
	}

	void DinoActionNode::Serialize(const BHive::SerializedProperties &props)
	{
		BHive::Node::Serialize(props);
		props.TryGetPropertyValue("Radius", Radius);
		props.TryGetPropertyValue("Range", Range);
		props.TryGetPropertyValue("TargetKey", TargetKey);
	}

	BHive::Node::State DinoActionNode::GetAction(BHive::AIContext &ctx)
	{
		DinoComponent *agent = GetAgent(ctx.self);
		if (!agent)
		{
			if (!mLoggedMissingAgent)
			{
				LOG_ERROR("DinoActionNode '{}' requires DinoComponent on its owner", GetName());
				mLoggedMissingAgent = true;
			}
			return Node::State::Failure;
		}

		const std::string &action = GetName();
		if (action == "Flee")
		{
			glm::vec3 away = agent->AttackerPosition - Position(ctx.self);
			if (agent->AttackerID)
			{
				if (auto *attacker = FindByID(ctx.self->GetWorld(), agent->AttackerID))
					away = Position(attacker) - Position(ctx.self);
			}
			away.y = 0.0f;
			if (glm::length(away) < 1e-3f)
				away = {1.0f, 0.0f, 0.0f};
			away = glm::normalize(away);
			const glm::vec3 fleePoint = Position(ctx.self) - away * Radius;
			if (!SetVector(ctx, TargetKey.empty() ? "fleeTarget" : TargetKey, fleePoint))
				return Node::State::Failure;
			agent->State = "Fleeing";
			agent->Fleeing = true;
			return Node::State::Success;
		}
		if (action == "Retaliate")
		{
			auto *target = FindNearest(ctx.self, {"Dinosaur"}, Range > 0.0f ? Range : 5.5f);
			return AttackTarget(*agent, target, 1.0f) ? Node::State::Running : Node::State::Failure;
		}
		if (action == "Attack")
		{
			return AttackTarget(*agent, FindTarget(ctx, *agent), 1.6f) ? Node::State::Running : Node::State::Failure;
		}
		if (action == "Chase")
		{
			if (!agent->Alerted)
				return Node::State::Failure;

			const glm::vec3 current = Position(ctx.self);
			glm::vec3 toGoal = agent->LastKnownPosition - current;
			toGoal.y = 0.0f;
			if (!agent->TargetVisible && glm::length(toGoal) < 3.0f)
			{
				agent->TargetID = BHive::NullID;
				agent->AlertTimer = 0.0f;
				agent->State = "Idle";
				StopMoving(ctx.self);
				ctx.blackboard.Clear("chaseTarget");
				return Node::State::Running;
			}
			if (!SetVector(ctx, "chaseTarget", agent->LastKnownPosition))
				return Node::State::Failure;
			agent->State = "Chasing";
			return Node::State::Success;
		}
		if (action == "Sleep")
		{
			agent->Sleeping = true;
			agent->State = "Sleeping";
			StopMoving(ctx.self);
			return Node::State::Running;
		}
		if (action == "PreyBite" || action == "RexBite")
		{
			BHive::GameObject *target = nullptr;
			if (action == "RexBite")
			{
				target = FindByID(ctx.self->GetWorld(), agent->RexID);
				if (!target)
					target = FindNearest(ctx.self, {"Carnivore"}, 30.0f);
			}
			else
				target = FindByID(ctx.self->GetWorld(), agent->PreyID);
			return AttackTarget(*agent, target, 0.9f) ? Node::State::Running : Node::State::Failure;
		}
		if (action == "TrackPrey" || action == "TrackRex")
		{
			auto *target = action == "TrackRex" ? FindByID(ctx.self->GetWorld(), agent->RexID) : FindByID(ctx.self->GetWorld(), agent->PreyID);
			if (action == "TrackRex" && !target)
			{
				target = FindNearest(ctx.self, {"Carnivore"}, 30.0f);
				if (target)
					agent->RexID = target->GetID();
			}
			const std::string key = action == "TrackRex" ? "rexTarget" : "preyTarget";
			if (!target || !SetVector(ctx, key, Position(target)))
				return Node::State::Failure;
			agent->State = action == "TrackRex" ? "Chasing" : "Stalking";
			return Node::State::Success;
		}
		if (action == "Follow")
		{
			auto *leader = FindByID(ctx.self->GetWorld(), agent->LeaderID);
			if (!leader)
				return Node::State::Failure;
			glm::vec3 toLeader = Position(leader) - Position(ctx.self);
			toLeader.y = 0.0f;
			if (glm::length(toLeader) < 9.0f)
			{
				agent->State = "Idle";
				StopMoving(ctx.self);
				return Node::State::Running;
			}
			if (!SetVector(ctx, "followTarget", Position(leader)))
				return Node::State::Failure;
			agent->State = "Wandering";
			return Node::State::Success;
		}
		if (action == "Hunt")
		{
			glm::vec3 currentTarget{0.0f};
			const bool targetSet = GetVector(ctx, "huntTarget", currentTarget);
			glm::vec3 toGoal = targetSet ? currentTarget - Position(ctx.self) : glm::vec3(0.0f);
			toGoal.y = 0.0f;
			if (!targetSet || agent->HuntRepickTimer <= 0.0f || glm::length(toGoal) < 2.0f)
			{
				const glm::vec3 center = agent->HuntCenter == glm::vec3(0.0f) ? Position(ctx.self) : agent->HuntCenter;
				glm::vec3 point;
				if (!PickReachablePoint(ctx.self, center, Radius, point) || !SetVector(ctx, "huntTarget", point))
					return Node::State::Failure;
				agent->HuntRepickTimer = 7.0f;
			}
			agent->State = "Hunting";
			return Node::State::Success;
		}
		if (action == "CallPack")
		{
			auto *prey = FindByID(ctx.self->GetWorld(), agent->PreyID);
			if (!prey)
				return Node::State::Failure;
			StopMoving(ctx.self);
			FaceToward(ctx.self, Position(prey) - Position(ctx.self));
			agent->State = "Calling";
			for (const auto &[id, object] : ctx.self->GetWorld()->GetGameObjects())
			{
				if (!object || object.get() == ctx.self || FlatDistance(Position(ctx.self), Position(object.get())) > Radius)
					continue;
				if (auto *packMember = GetAgent(object.get()); packMember && packMember->Kind == "Dinosaur" && packMember->PackRoaming)
				{
					packMember->PreyID = agent->PreyID;
					packMember->PreyCalled = true;
				}
			}
			return Node::State::Success;
		}
		if (action == "FinishCall")
		{
			if (!agent->PreyID)
				return Node::State::Failure;
			int packSize = 0;
			for (const auto &[id, object] : ctx.self->GetWorld()->GetGameObjects())
			{
				if (auto *member = GetAgent(object.get()); member && member->Kind == "Dinosaur" && member->PackRoaming && member->PreyID == agent->PreyID
														   && FlatDistance(Position(ctx.self), Position(object.get())) <= Radius)
					++packSize;
			}
			if (packSize < 2)
			{
				agent->PreyID = BHive::NullID;
				agent->PreyCalled = false;
				return Node::State::Failure;
			}
			agent->PreyCalled = true;
			return Node::State::Success;
		}
		if (action == "ClaimPlant")
		{
			if (!ctx.blackboard.IsSet("foodPlant") || !ctx.blackboard.Has<void *>("foodPlant"))
				return Node::State::Failure;
			auto *food = static_cast<DinoComponent *>(ctx.blackboard.Get<void *>("foodPlant"));
			if (!food || food->Kind != "Food" || food->FoodFullness <= 0.0f || (food->ClaimedBy && food->ClaimedBy != ctx.self->GetID()))
				return Node::State::Failure;
			if (agent->ClaimedFoodID)
			{
				if (auto *previous = GetAgent(FindByID(ctx.self->GetWorld(), agent->ClaimedFoodID)))
					previous->ClaimedBy = BHive::NullID;
			}
			food->ClaimedBy = ctx.self->GetID();
			agent->ClaimedFoodID = food->GetOwner()->GetID();
			agent->State = "Seeking";
			return Node::State::Success;
		}
		if (action == "BeginEat")
		{
			auto *food = GetAgent(ResolveFood(ctx, *agent));
			if (!food || food->FoodFullness <= 0.0f || food->ClaimedBy != ctx.self->GetID())
				return Node::State::Failure;
			StopMoving(ctx.self);
			FaceToward(ctx.self, Position(food->GetOwner()) - Position(ctx.self));
			agent->State = "Eating";
			return Node::State::Success;
		}
		if (action == "FinishEat")
		{
			if (auto *food = GetAgent(ResolveFood(ctx, *agent)))
			{
				food->FoodFullness = std::max(0.0f, food->FoodFullness - 0.4f);
				food->ClaimedBy = BHive::NullID;
			}
			agent->ClaimedFoodID = BHive::NullID;
			agent->Hunger = std::max(0.0f, agent->Hunger - 0.4f);
			agent->State = "Idle";
			return Node::State::Success;
		}
		if (action == "React")
		{
			auto *threat = FindNearest(ctx.self, {"Dinosaur", "Carnivore"}, Radius);
			if (!threat && agent->HurtTimer <= 0.0f)
			{
				agent->Threatened = false;
				return Node::State::Failure;
			}
			const glm::vec3 threatPosition = threat ? Position(threat) : agent->AttackerPosition;
			const float distance = FlatDistance(Position(ctx.self), threatPosition);
			const bool canDefend = agent->CollisionRadius > 1.2f && agent->HurtTimer <= 0.0f;
			if (canDefend && distance < Range)
			{
				return AttackTarget(*agent, threat, 1.3f) ? Node::State::Running : Node::State::Failure;
			}
			if (threat)
				agent->AttackerID = threat->GetID();
			agent->AttackerPosition = threatPosition;
			agent->State = "Fleeing";
			agent->Fleeing = true;
			agent->FleeTimer = 4.0f;
			glm::vec3 away = Position(ctx.self) - threatPosition;
			away.y = 0.0f;
			if (glm::length(away) < 1e-3f)
				away = {1.0f, 0.0f, 0.0f};
			away = glm::normalize(away);
			if (ctx.self->HasComponent<BHive::PhysicsComponent>())
				ctx.self->GetComponent<BHive::PhysicsComponent>()->SetVelocity(away * agent->Speed);
			return Node::State::Running;
		}
		if (action == "Rest")
		{
			agent->Sleeping = true;
			agent->State = "Sleeping";
			StopMoving(ctx.self);
			return Node::State::Running;
		}
		if (action == "WanderAction" || action == "StartWander")
		{
			agent->State = "Wandering";
			return Node::State::Success;
		}
		if (action == "StartRest")
		{
			agent->State = "Idle";
			return Node::State::Success;
		}

		LOG_ERROR("Unknown DinoActionNode operation '{}'", action);
		return Node::State::Failure;
	}

	void DinoConditionNode::Serialize(const BHive::SerializedProperties &props)
	{
		BHive::Node::Serialize(props);
		props.TryGetPropertyValue("Range", Range);
		props.TryGetPropertyValue("RequirePreyCalled", RequirePreyCalled);
		props.TryGetPropertyValue("Key", Key);
	}

	bool DinoConditionNode::GetConditional(BHive::AIContext &ctx)
	{
		auto *agent = GetAgent(ctx.self);
		if (!agent)
		{
			if (!mLoggedMissingAgent)
			{
				LOG_ERROR("DinoConditionNode '{}' requires DinoComponent on its owner", GetName());
				mLoggedMissingAgent = true;
			}
			return false;
		}

		const std::string &condition = GetName();
		bool result = false;
		if (condition == "IsFleeing")
			result = agent->Fleeing;
		else if (condition == "RaptorInReach")
			result = FindNearest(ctx.self, {"Dinosaur"}, Range > 0.0f ? Range : 5.5f) != nullptr;
		else if (condition == "AttackRange")
		{
			auto *target = FindTarget(ctx, *agent);
			result = agent->Alerted && target && FlatDistance(Position(ctx.self), Position(target)) < (Range > 0.0f ? Range : agent->AttackRange);
		}
		else if (condition == "Alerted" || condition == "ChaseRange")
			result = agent->Alerted;
		else if (condition == "IsSleeping")
			result = agent->Sleeping;
		else if (condition == "PreyInReach")
		{

			auto *prey = FindByID(ctx.self->GetWorld(), agent->PreyID);
			auto health = prey->GetComponent<HealthComponent>();
			if (!health)
				return false;

			auto *preyAgent = GetAgent(prey);
			result = preyAgent && health->IsAlive() && (!RequirePreyCalled || agent->PreyCalled)
					 && FlatDistance(Position(ctx.self), Position(prey)) <= preyAgent->CollisionRadius + (Range > 0.0f ? Range : 1.7f);
		}
		else if (condition == "HasPrey")
		{
			auto *prey = FindByID(ctx.self->GetWorld(), agent->PreyID);
			auto *preyAgent = GetAgent(prey);
			auto health = prey->GetComponent<HealthComponent>();
			if (!health)
				return false;

			result = prey && health->IsAlive() && (!RequirePreyCalled || agent->PreyCalled);
		}
		else if (condition == "HasRex")
			result = FindByID(ctx.self->GetWorld(), agent->RexID) || FindNearest(ctx.self, {"Carnivore"}, Range > 0.0f ? Range : 30.0f);
		else if (condition == "RexInReach")
		{
			auto *rex = FindByID(ctx.self->GetWorld(), agent->RexID);
			if (!rex)
				rex = FindNearest(ctx.self, {"Carnivore"}, Range > 0.0f ? Range : 30.0f);
			result = rex && FlatDistance(Position(ctx.self), Position(rex)) <= (Range > 0.0f ? Range : 4.2f);
		}
		else if (condition == "HasLeader")
			result = FindByID(ctx.self->GetWorld(), agent->LeaderID) != nullptr;
		else if (condition == "NotHasTarget")
			result = !ctx.blackboard.IsSet(Key);
		else if (condition == "IsHunting")
			result = agent->HuntTimer > 0.0f;
		else if (condition == "NeedsPackCall")
			result = agent->PreyID && !agent->PreyCalled && FindByID(ctx.self->GetWorld(), agent->PreyID);
		else if (condition == "NeedsRest")
		{
			auto health = ctx.self->GetComponent<HealthComponent>();
			if (!health)
				return false;

			const float healthFraction = health->GetRatio();
			const bool wasResting = agent->Resting;
			agent->Resting = wasResting ? healthFraction < agent->HealedHealthFraction : healthFraction < agent->RestHealthFraction && agent->HurtTimer <= 0.0f;
			if (wasResting && !agent->Resting)
			{
				agent->Sleeping = false;
				agent->State = "Idle";
			}
			result = agent->Resting;
		}
		else if (condition == "IsHungry")
			result = agent->Hunger > agent->ForageHunger;
		else if (condition == "IsThreatened")
		{
			agent->Threatened = IsThreatened(ctx.self, *agent);
			result = agent->Threatened;
		}
		else
		{
			LOG_ERROR("Unknown DinoConditionNode operation '{}'", condition);
			return false;
		}

		return result;
	}

	void DinoMoveTo::Serialize(const BHive::SerializedProperties &props)
	{
		BHive::MoveTo::Serialize(props);
		props.TryGetPropertyValue("SpeedScale", SpeedScale);
	}

	void DinoMoveTo::OnStart(BHive::AIContext &ctx)
	{
		auto *agent = GetAgent(ctx.self);
		if (!agent)
			return;
		Speed = agent->Speed * SpeedScale;
		BHive::MoveTo::OnStart(ctx);
	}

	BHive::Node::State DinoMoveTo::OnExecute(BHive::AIContext &ctx)
	{
		auto *agent = GetAgent(ctx.self);
		if (!agent)
		{
			if (!mLoggedMissingAgent)
			{
				LOG_ERROR("DinoMoveTo '{}' requires DinoComponent on its owner", GetName());
				mLoggedMissingAgent = true;
			}
			return BHive::Node::State::Failure;
		}
		Speed = agent->Speed * SpeedScale;
		return BHive::MoveTo::OnExecute(ctx);
	}

	void DinoFindFood::Serialize(const BHive::SerializedProperties &props)
	{
		BHive::Node::Serialize(props);
		props.TryGetPropertyValue("LocationKey", LocationKey);
		props.TryGetPropertyValue("DataKey", DataKey);
		props.TryGetPropertyValue("Radius", Radius);
		props.TryGetPropertyValue("FailCooldown", FailCooldown);
	}

	BHive::Node::State DinoFindFood::OnExecute(BHive::AIContext &ctx)
	{
		mCooldown = std::max(0.0f, mCooldown - ctx.deltaTime);
		if (mCooldown > 0.0f)
			return Node::State::Failure;

		auto *agent = GetAgent(ctx.self);
		if (!agent || !ctx.self->GetWorld() || !ctx.blackboard.Has<glm::vec3>(LocationKey) || !ctx.blackboard.Has<void *>(DataKey))
		{
			if (!mLoggedMissingAgent)
			{
				LOG_ERROR("DinoFindFood '{}' requires DinoComponent and declared blackboard keys", GetName());
				mLoggedMissingAgent = true;
			}
			return Node::State::Failure;
		}

		DinoComponent *best = nullptr;
		float bestScore = -std::numeric_limits<float>::infinity();
		const glm::vec3 origin = Position(ctx.self);
		auto &grid = ctx.self->GetWorld()->GetNavigationSystem().GetGrid();
		for (const auto &[id, object] : ctx.self->GetWorld()->GetGameObjects())
		{
			if (!object || object.get() == ctx.self)
				continue;
			auto *food = GetAgent(object.get());
			if (!food || food->Kind != "Food" || food->FoodFullness <= 0.0f || (food->ClaimedBy && food->ClaimedBy != ctx.self->GetID()))
				continue;

			const glm::vec3 position = Position(object.get());
			const float distance = FlatDistance(origin, position);
			if (distance > Radius)
				continue;

			if (grid.Width > 0)
			{
				const glm::ivec2 from = grid.WorldToGrid(origin);
				const glm::ivec2 to = grid.WorldToGrid(position);
				if (!grid.IsWalkable(to.x, to.y) || !grid.Connected(from.x, from.y, to.x, to.y))
					continue;
			}

			if (FindNearest(object.get(), {"Dinosaur"}, 14.0f) || FindNearest(object.get(), {"Carnivore"}, 24.0f))
				continue;

			const float score = 1.0f - distance / Radius + food->FoodFullness * 0.5f;
			if (score > bestScore)
			{
				bestScore = score;
				best = food;
			}
		}

		if (!best)
		{
			mCooldown = FailCooldown;
			return Node::State::Failure;
		}

		if (!SetVector(ctx, LocationKey, Position(best->GetOwner())))
		{
			LOG_ERROR("DinoFindFood '{}' could not write location key '{}'", GetName(), LocationKey);
			return Node::State::Failure;
		}
		ctx.blackboard.Set<void *>(DataKey, best);
		return Node::State::Success;
	}

	RTTR_REGISTRATION
	{
		{
			BEGIN_REFLECT(DinoComponent)(META_DATA(BHive::EClassMetaData::ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Kind)
				REFLECT_PROPERTY(State) REFLECT_PROPERTY(Speed) REFLECT_PROPERTY(Damage) REFLECT_PROPERTY(AttackRange) REFLECT_PROPERTY(CollisionRadius) REFLECT_PROPERTY(Hunger)
					REFLECT_PROPERTY(HungerRate) REFLECT_PROPERTY(ForageHunger) REFLECT_PROPERTY(RestHealthFraction) REFLECT_PROPERTY(HealedHealthFraction)
						REFLECT_PROPERTY(FoodFullness) REFLECT_PROPERTY(Alerted) REFLECT_PROPERTY(Fleeing) REFLECT_PROPERTY(Sleeping) REFLECT_PROPERTY(Threatened)
							REFLECT_PROPERTY(PreyCalled) REFLECT_PROPERTY(PackRoaming) REFLECT_PROPERTY(TargetID) REFLECT_PROPERTY(PreyID) REFLECT_PROPERTY(LeaderID)
								REFLECT_PROPERTY(RexID) REFLECT_PROPERTY(AttackerID) REFLECT_PROPERTY(HuntTimer) REFLECT_PROPERTY(HuntCenter) COMPONENT_IMPL();
		}
		{
			BEGIN_REFLECT(DinoActionNode) REFLECT_CONSTRUCTOR();
		}
		{
			BEGIN_REFLECT(DinoConditionNode) REFLECT_CONSTRUCTOR();
		}
		{
			BEGIN_REFLECT(DinoMoveTo) REFLECT_CONSTRUCTOR();
		}
		{
			BEGIN_REFLECT(DinoFindFood) REFLECT_CONSTRUCTOR();
		}
	}
} // namespace DinoIsland

REGISTER_COMPONENT_SERIALIZER(DinoIsland::DinoComponent)
