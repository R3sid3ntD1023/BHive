#pragma once

#include "asset/AssetHandle.h"
#include "runtime/Component.h"
#include "runtime/ITickable.h"

namespace BHive
{
	class AudioSource;

	struct BHIVE_API AudioComponent : public Component, public ITickable
	{
	public:
		void Begin() override;

		void Update(float dt) override;

		void End() override;

		template <typename Ar>
		void Serialize(Ar &ar);

		bool AutoPlay{false};

		AssetHandle<AudioSource> Audio;

		REFLECTABLEV(Component, ITickable)
	};

	REFLECT_EXTERN(AudioComponent)
} // namespace BHive