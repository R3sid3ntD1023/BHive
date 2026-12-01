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

		virtual void Save(cereal::BinaryOutputArchive &ar) const;
		virtual void Load(cereal::BinaryInputArchive &ar);

		bool AutoPlay{false};

		AssetHandle<AudioSource> Audio;

		REFLECTABLEV(Component, ITickable)
	};

	REFLECT_EXTERN(AudioComponent)
} // namespace BHive