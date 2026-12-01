#include "AIPerception.h"
#include "gfx/renderers/LineRenderer.h"
#include "physics/HitResult.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"

namespace BHive
{
	namespace
	{
		FTransform AtPosition(const glm::vec3 &position)
		{
			FTransform transform;
			transform.Translation = position;
			return transform;
		}

		FColor StimulusColor(StimulusType type)
		{
			switch (type)
			{
			case StimulusType::Sight:
				return FColor::Green;
			case StimulusType::Hearing:
				return FColor::Cyan;
			case StimulusType::Touch:
				return FColor::Magenta;
			case StimulusType::Damage:
				return FColor::Red;
			}
			return FColor::White;
		}
	} // namespace

	bool SightStimulus::CanSee(const StimulusContext &context) const
	{
		if (!context.Target || context.Target == &context.Self || context.Config.SightRange <= 0.0f)
			return false;

		const glm::vec3 eye = context.Self.GetWorldTransform().Translation + glm::vec3(0.0f, context.Config.EyeHeight, 0.0f);
		const glm::vec3 targetPosition = context.Target->GetWorldTransform().Translation;
		const glm::vec3 toTarget = targetPosition - eye;
		const float distance = glm::length(toTarget);
		if (distance > context.Config.SightRange)
			return false;
		if (distance < 1e-3f)
			return true;

		const glm::vec3 flatToTarget{toTarget.x, 0.0f, toTarget.z};
		const glm::vec3 forward = context.Self.GetWorldTransform().GetForward();
		const glm::vec3 flatForward{forward.x, 0.0f, forward.z};
		if (glm::length(flatToTarget) > context.Config.CloseRange * 0.25f &&
			glm::length(flatForward) > 1e-3f &&
			glm::dot(glm::normalize(flatToTarget), glm::normalize(flatForward)) <
				std::cos(glm::radians(context.Config.SightFovDegrees * 0.5f)))
			return false;

		FHitResult hit;
		if (!context.Self.GetWorld()->RayCast(eye, toTarget / distance, distance, hit))
			return true;
		return hit.Object == context.Target || hit.Distance >= distance - 0.3f;
	}

	void SightStimulus::Update(const StimulusContext &context, std::vector<StimulusResult> &results)
	{
		mTimer -= context.DeltaTime;
		if (mTimer <= 0.0f)
		{
			mTimer = std::max(context.Config.SightInterval, 0.0f);
			mCanSeeTarget = CanSee(context);
		}

		if (!mCanSeeTarget || !context.Target)
			return;

		const glm::vec3 selfPosition = context.Self.GetWorldTransform().Translation;
		const glm::vec3 targetPosition = context.Target->GetWorldTransform().Translation;
		const float distance = glm::distance(selfPosition, targetPosition);
		const float falloff = 1.0f - std::clamp(distance / context.Config.SightRange, 0.0f, 1.0f);
		float strength = context.Config.SightRate * (0.25f + 0.75f * falloff) * context.DeltaTime;
		if (distance < context.Config.CloseRange)
			strength *= 3.0f;

		results.push_back({StimulusType::Sight, targetPosition, strength, context.Target->GetID()});
	}

	void SightStimulus::DrawDebug(const StimulusContext &context, const std::vector<StimulusResult> &, LineRenderer &lines, int32_t entityID) const
	{
		if (context.Config.SightRange <= 0.0f)
			return;

		const glm::vec3 origin = context.Self.GetWorldTransform().Translation;
		const glm::vec3 ground = origin - glm::vec3(0.0f, 0.4f, 0.0f);
		const glm::vec3 forward3D = context.Self.GetWorldTransform().GetForward();
		const glm::vec3 flatForward{forward3D.x, 0.0f, forward3D.z};
		if (glm::length(flatForward) < 1e-3f)
			return;
		const glm::vec3 forward = glm::normalize(flatForward);

		const FColor color = FColor::Green;
		lines.DrawCircle(context.Config.SightRange, 32, {}, color, AtPosition(ground), entityID);

		const glm::vec3 right{-forward.z, 0.0f, forward.x};
		const float halfAngle = glm::radians(context.Config.SightFovDegrees * 0.5f);
		const uint32_t segments = 16;
		glm::vec3 previous = ground + (forward * std::cos(halfAngle) - right * std::sin(halfAngle)) * context.Config.SightRange;
		for (uint32_t i = 1; i <= segments; ++i)
		{
			const float angle = -halfAngle + 2.0f * halfAngle * static_cast<float>(i) / segments;
			const glm::vec3 direction = forward * std::cos(angle) + right * std::sin(angle);
			const glm::vec3 current = ground + direction * context.Config.SightRange;
			lines.DrawLine(previous, current, color, {}, entityID);
			previous = current;
		}

		lines.DrawLine(ground, ground + (forward * std::cos(halfAngle) - right * std::sin(halfAngle)) * context.Config.SightRange, color, {}, entityID);
		lines.DrawLine(ground, ground + (forward * std::cos(halfAngle) + right * std::sin(halfAngle)) * context.Config.SightRange, color, {}, entityID);
	}

	void NoiseStimulus::Update(const StimulusContext &context, std::vector<StimulusResult> &results)
	{
		World *world = context.Self.GetWorld();
		uint64_t newestNoiseID = mLastNoiseID;
		for (const NoiseEvent &noise : world->GetNoiseEvents())
		{
			if (noise.ID <= mLastNoiseID)
				continue;
			newestNoiseID = std::max(newestNoiseID, noise.ID);
			if (noise.Source == context.Self.GetID())
				continue;

			const float reach = noise.Radius * context.Config.HearingSensitivity;
			const float distance = glm::distance(context.Self.GetWorldTransform().Translation, noise.Position);
			if (reach > 0.0f && distance <= reach)
				results.push_back({StimulusType::Hearing, noise.Position, (1.0f - distance / reach) * 1.6f + 0.2f, noise.Source});
		}
		mLastNoiseID = newestNoiseID;
	}

	void NoiseStimulus::DrawDebug(const StimulusContext &context, const std::vector<StimulusResult> &, LineRenderer &lines, int32_t entityID) const
	{
		for (const NoiseEvent &noise : context.Self.GetWorld()->GetNoiseEvents())
		{
			if (noise.Source == context.Self.GetID())
				continue;

			const float radius = noise.Radius * context.Config.HearingSensitivity;
			if (radius > 0.0f)
				lines.DrawCircle(radius, 24, {}, FColor::Cyan, AtPosition(noise.Position), entityID);
		}
	}

	void TouchStimulus::Update(const StimulusContext &context, std::vector<StimulusResult> &results)
	{
		if (!context.Target || context.Target == &context.Self)
			return;

		const glm::vec3 selfPosition = context.Self.GetWorldTransform().Translation;
		const glm::vec3 targetPosition = context.Target->GetWorldTransform().Translation;
		glm::vec3 offset = targetPosition - selfPosition;
		offset.y = 0.0f;
		if (glm::length(offset) < context.Config.TouchRadius)
			results.push_back({StimulusType::Touch, targetPosition, 1.0f, context.Target->GetID()});
	}

	void TouchStimulus::DrawDebug(const StimulusContext &context, const std::vector<StimulusResult> &, LineRenderer &lines, int32_t entityID) const
	{
		if (context.Config.TouchRadius > 0.0f)
		{
			const glm::vec3 ground = context.Self.GetWorldTransform().Translation - glm::vec3(0.0f, 0.4f, 0.0f);
			lines.DrawCircle(context.Config.TouchRadius, 24, {}, FColor::Magenta, AtPosition(ground), entityID);
		}
	}

	void DamageStimulus::Report(float amount, const glm::vec3 &attackerPosition)
	{
		if (amount <= 0.0f)
			return;

		mPending.push_back({StimulusType::Damage, attackerPosition, amount, NullID});
	}

	void DamageStimulus::Update(const StimulusContext &context, std::vector<StimulusResult> &results)
	{
		for (StimulusResult &stimulus : mPending)
		{
			if (context.Config.DamageThreshold > 0.0f)
				stimulus.Strength /= context.Config.DamageThreshold;
			results.push_back(stimulus);
		}
		mPending.clear();
	}

	void AIPerception::Update(float dt, GameObject &self, GameObject *target)
	{
		mResults.clear();
		const StimulusContext context{dt, self, target, Config};
		for (const auto &stimulus : mStimuli)
			stimulus->Update(context, mResults);
	}

	void AIPerception::SetStimuli(const std::vector<StimulusType> &stimuli)
	{
		if (stimuli == mStimulusTypes)
			return;

		mStimulusTypes = stimuli;
		mStimuli.clear();
		for (StimulusType type : mStimulusTypes)
		{
			switch (type)
			{
			case StimulusType::Sight:
				mStimuli.emplace_back(CreateScope<SightStimulus>());
				break;
			case StimulusType::Hearing:
				mStimuli.emplace_back(CreateScope<NoiseStimulus>());
				break;
			case StimulusType::Touch:
				mStimuli.emplace_back(CreateScope<TouchStimulus>());
				break;
			case StimulusType::Damage:
				mStimuli.emplace_back(CreateScope<DamageStimulus>());
				break;
			}
		}
	}

	void AIPerception::OnDamaged(float amount, const glm::vec3 &attackerPosition)
	{
		for (const auto &stimulus : mStimuli)
		{
			if (auto *damageStimulus = dynamic_cast<DamageStimulus *>(stimulus.get()))
				damageStimulus->Report(amount, attackerPosition);
		}
	}

	void AIPerception::DrawDebug(GameObject &self, GameObject *target, LineRenderer &lines, int32_t entityID) const
	{
		const StimulusContext context{0.0f, self, target, Config};
		for (const auto &stimulus : mStimuli)
			stimulus->DrawDebug(context, mResults, lines, entityID);

		const glm::vec3 origin = self.GetWorldTransform().Translation + glm::vec3(0.0f, Config.EyeHeight, 0.0f);
		for (const StimulusResult &result : mResults)
		{
			const FColor color = StimulusColor(result.Type);
			lines.DrawLine(origin, result.Position, color, {}, entityID);
			lines.DrawSphere(0.2f, 8, {}, color, AtPosition(result.Position), entityID);
		}
	}

	AIPerception::AIPerception(const AIPerception &other)
		: Config(other.Config),
		  mStimulusTypes(other.mStimulusTypes),
		  mResults(other.mResults)
	{
		for (const auto &stimulus : other.mStimuli)
			mStimuli.emplace_back(stimulus->Clone());
	}

	AIPerception &AIPerception::operator=(const AIPerception &other)
	{
		if (this == &other)
			return *this;

		Config = other.Config;
		mStimulusTypes = other.mStimulusTypes;
		mResults = other.mResults;
		mStimuli.clear();
		for (const auto &stimulus : other.mStimuli)
			mStimuli.emplace_back(stimulus->Clone());
		return *this;
	}

	REFLECT(PerceptionConfig)
	{
		BEGIN_REFLECT(PerceptionConfig) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(SightRange)
			REFLECT_PROPERTY(SightFovDegrees) REFLECT_PROPERTY(CloseRange) REFLECT_PROPERTY(SightRate)
				REFLECT_PROPERTY(EyeHeight) REFLECT_PROPERTY(SightInterval) REFLECT_PROPERTY(HearingSensitivity)
					REFLECT_PROPERTY(TouchRadius) REFLECT_PROPERTY(DamageThreshold);
	}

	REFLECT(StimulusType)
	{
		BEGIN_REFLECT_ENUM(StimulusType)
		(ENUM_VALUE(Sight), ENUM_VALUE(Hearing), ENUM_VALUE(Touch), ENUM_VALUE(Damage));
	}
} // namespace BHive
