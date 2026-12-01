#pragma once

#include "core/Core.h"

namespace BHive
{
	class AudioSource;

	struct FAudioListener
	{
		glm::vec3 Position{0.0f, 0.0f, 0.0f};
		glm::vec3 Forward{0.0f, 0.0f, -1.0f};
		glm::vec3 Up{0.0f, 1.0f, 0.0f};
	};

	class BHIVE_API AudioContext
	{
	public:
		void Init();

		void Shutdown();

		void PrintDeviceInfo();

		void SetListener(const FAudioListener &listener);

	private:
		void *mAlContext = nullptr;
		void *mAudioDevice = nullptr;
	};
} // namespace BHive