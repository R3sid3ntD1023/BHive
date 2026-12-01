#pragma once

#include "ai/AIPerception.h"
#include "core/delegates/MultiEventDelegate.h"
#include "runtime/Component.h"
#include "runtime/ITickable.h"

namespace BHive
{
	DECLARE_MULTI_EVENT(FOnStimulus, const StimulusResult &);

	struct BHIVE_API AIPerceptionComponent : public Component, public ITickable
	{
		UUID TargetID{NullID};
		PerceptionConfig Config;
		std::vector<StimulusType> Stimuli;
		bool DebugDrawEnabled = false;
		FOnStimulusEvent OnStimulusEvent;

		void Update(float dt) override;
		void OnRender(const FComponentRenderContext &context) override;
		void OnDamaged(float amount, const glm::vec3 &attackerPosition);

		template <typename T>
		void AddStimulus()
		{
			static_assert(std::is_base_of_v<Stimulus, T>);
			if (std::find(Stimuli.begin(), Stimuli.end(), T::Type) == Stimuli.end())
				Stimuli.push_back(T::Type);
			mPerception.SetStimuli(Stimuli);
		}

		void ClearStimuli()
		{
			Stimuli.clear();
			mPerception.ClearStimuli();
		}
		const std::vector<StimulusResult> &GetStimuli() const { return mPerception.GetStimuli(); }

		void Save(cereal::BinaryOutputArchive &ar) const override;
		void Load(cereal::BinaryInputArchive &ar) override;

		REFLECTABLEV(Component, ITickable)

	private:
		AIPerception mPerception;
	};

	REFLECT_EXTERN(AIPerceptionComponent)
} // namespace BHive
