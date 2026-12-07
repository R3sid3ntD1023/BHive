#pragma once

#include "Stimulus.h"

namespace BHive
{
	struct BHIVE_API PerceptionConfig
	{
		float SightRange = 40.0f;
		float SightFovDegrees = 110.0f;
		float CloseRange = 6.0f;
		float SightRate = 1.2f;
		float EyeHeight = 0.5f;
		float SightInterval = 0.1f;
		float HearingSensitivity = 1.0f;
		float TouchRadius = 1.6f;
		float DamageThreshold = 5.0f;

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP(SightRange), MAKE_NVP(SightFovDegrees), MAKE_NVP(CloseRange), MAKE_NVP(SightRate), MAKE_NVP(EyeHeight), MAKE_NVP(SightInterval),
			   MAKE_NVP(HearingSensitivity), MAKE_NVP(TouchRadius), MAKE_NVP(DamageThreshold));
		}

		REFLECTABLEV()
	};

	class BHIVE_API AIPerception
	{
	public:
		AIPerception() = default;
		AIPerception(const AIPerception &other);
		AIPerception &operator=(const AIPerception &other);

		PerceptionConfig Config;

		void Update(float dt, GameObject &self, GameObject *target);
		void OnDamaged(float amount, const glm::vec3 &attackerPosition);
		void DrawDebug(GameObject &self, GameObject *target, LineRenderer &lines, int32_t entityID) const;

		void SetStimuli(const std::vector<StimulusType> &stimuli);
		void ClearStimuli() { SetStimuli({}); }
		const std::vector<StimulusResult> &GetStimuli() const { return mResults; }

	private:
		std::vector<Scope<Stimulus>> mStimuli;
		std::vector<StimulusType> mStimulusTypes;
		std::vector<StimulusResult> mResults;
	};

	REFLECT_EXTERN(PerceptionConfig)
} // namespace BHive
