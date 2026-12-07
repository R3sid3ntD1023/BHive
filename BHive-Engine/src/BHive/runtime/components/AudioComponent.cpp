#include "AudioComponent.h"
#include "audio/AudioSource.h"
#include "runtime/GameObject.h"

namespace BHive
{
	void AudioComponent::Begin()
	{
		if (Audio)
		{
			auto position = GetOwner()->GetWorldTransform().Translation;
			Audio->SetPosition(position.x, position.y, position.z);
			Audio->SetSpatial(true);
			if (AutoPlay)
				Audio->Play();
		}
	}

	void AudioComponent::Update(float)
	{
		GameObject *owner = GetOwner();
		if (!owner || !Audio)
			return;

		const glm::vec3 position = owner->GetWorldTransform().Translation;
		Audio->SetPosition(position.x, position.y, position.z);
	}

	void AudioComponent::End()
	{
		if (Audio && Audio->IsPlaying())
			Audio->Stop();
	}

	template <typename Ar>
	void AudioComponent::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(AutoPlay), MAKE_NVP(Audio));
	}

	REFLECT(AudioComponent)
	{
		BEGIN_REFLECT(AudioComponent)
		(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(AutoPlay) REFLECT_PROPERTY(Audio) COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::AudioComponent)