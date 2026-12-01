#pragma once

#include "runtime/Component.h"
#include "runtime/ITickable.h"

namespace BHive
{
	struct BHIVE_API NoiseEmitterComponent : public Component, public ITickable
	{
		float Radius = 20.0f;
		float RepeatInterval = 0.5f;
		float WaveDuration = 1.0f;
		bool DebugDrawEnabled = false;

		void Update(float dt) override;
		void OnRender(const FComponentRenderContext &context) override;
		void Save(cereal::BinaryOutputArchive &ar) const override;
		void Load(cereal::BinaryInputArchive &ar) override;

		REFLECTABLEV(Component, ITickable)

	private:
		struct DebugWave
		{
			glm::vec3 Position{0.0f};
			float Age = 0.0f;
		};

		float mTimer = 0.0f;
		std::vector<DebugWave> mWaves;
	};

	REFLECT_EXTERN(NoiseEmitterComponent)
} // namespace BHive
