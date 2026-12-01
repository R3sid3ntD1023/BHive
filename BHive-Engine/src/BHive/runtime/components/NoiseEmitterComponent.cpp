#include "NoiseEmitterComponent.h"
#include "gfx/renderers/Renderer.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"
#include "runtime/components/AudioComponent.h"
#include "audio/AudioSource.h"

namespace BHive
{
	void NoiseEmitterComponent::Update(float dt)
	{
		for (DebugWave &wave : mWaves)
			wave.Age += std::max(dt, 0.0f);
		std::erase_if(mWaves, [this](const DebugWave &wave) { return wave.Age >= WaveDuration; });

		GameObject *owner = GetOwner();
		if (!owner || !owner->HasComponent<AudioComponent>())
			return;

		const auto &audio = owner->GetComponent<AudioComponent>()->Audio;
		if (!audio || !audio->IsPlaying())
		{
			mTimer = 0.0f;
			return;
		}

		mTimer -= dt;
		if (mTimer <= 0.0f)
		{
			const glm::vec3 position = owner->GetWorldTransform().Translation;
			if (owner->GetWorld()->EmitNoise(position, Radius, owner->GetID()) != 0)
				mWaves.push_back({position, 0.0f});
			mTimer = std::max(RepeatInterval, 0.05f);
		}
	}

	void NoiseEmitterComponent::OnRender(const FComponentRenderContext &context)
	{
		if (!DebugDrawEnabled || WaveDuration <= 0.0f)
			return;

		for (const DebugWave &wave : mWaves)
		{
			const float progress = std::clamp(wave.Age / WaveDuration, 0.0f, 1.0f);
			const float waveRadius = Radius * progress;
			if (waveRadius <= 0.0f)
				continue;

			FTransform transform;
			transform.Translation = wave.Position;
			const FColor color{0.2f, 0.75f, 1.0f, 1.0f - progress};
			context.EngineRenderer.Line.DrawSphere(waveRadius, 20, {}, color, transform, context.EntityID);
		}
	}

	void NoiseEmitterComponent::Save(cereal::BinaryOutputArchive &ar) const
	{
		Component::Save(ar);
		ar(Radius, RepeatInterval, WaveDuration, DebugDrawEnabled);
	}

	void NoiseEmitterComponent::Load(cereal::BinaryInputArchive &ar)
	{
		Component::Load(ar);
		ar(Radius, RepeatInterval, WaveDuration, DebugDrawEnabled);
	}

	REFLECT(NoiseEmitterComponent)
	{
		BEGIN_REFLECT(NoiseEmitterComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true))
			REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Radius) REFLECT_PROPERTY(RepeatInterval) REFLECT_PROPERTY(WaveDuration)
				REFLECT_PROPERTY(DebugDrawEnabled) COMPONENT_IMPL();
	}
} // namespace BHive
