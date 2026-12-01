#include "AIPerceptionComponent.h"
#include "gfx/renderers/Renderer.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"

namespace BHive
{
	void AIPerceptionComponent::Update(float dt)
	{
		GameObject *owner = GetOwner();
		if (!owner)
			return;

		mPerception.Config = Config;
		mPerception.SetStimuli(Stimuli);
		auto target = TargetID ? owner->GetWorld()->GetGameObject(TargetID) : nullptr;
		mPerception.Update(dt, *owner, target.get());

		for (const StimulusResult &stimulus : mPerception.GetStimuli())
			OnStimulusEvent.Broadcast(stimulus);
	}

	void AIPerceptionComponent::OnRender(const FComponentRenderContext &context)
	{
		if (!DebugDrawEnabled)
			return;

		GameObject *owner = GetOwner();
		if (!owner)
			return;

		auto target = TargetID ? owner->GetWorld()->GetGameObject(TargetID) : nullptr;
		mPerception.DrawDebug(*owner, target.get(), context.EngineRenderer.Line, context.EntityID);
	}

	void AIPerceptionComponent::OnDamaged(float amount, const glm::vec3 &attackerPosition)
	{
		mPerception.Config = Config;
		mPerception.SetStimuli(Stimuli);
		mPerception.OnDamaged(amount, attackerPosition);
	}

	void AIPerceptionComponent::Save(cereal::BinaryOutputArchive &ar) const
	{
		Component::Save(ar);
		ar(TargetID, Config, Stimuli, DebugDrawEnabled);
	}

	void AIPerceptionComponent::Load(cereal::BinaryInputArchive &ar)
	{
		Component::Load(ar);
		ar(TargetID, Config, Stimuli, DebugDrawEnabled);
		mPerception.Config = Config;
		mPerception.SetStimuli(Stimuli);
	}

	REFLECT(AIPerceptionComponent)
	{
		BEGIN_REFLECT(AIPerceptionComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(TargetID) REFLECT_PROPERTY(Config)
			REFLECT_PROPERTY(Stimuli) REFLECT_PROPERTY(DebugDrawEnabled) COMPONENT_IMPL();
	}
} // namespace BHive
