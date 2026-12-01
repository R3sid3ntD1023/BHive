#pragma once

#include "core/UUID.h"

namespace BHive
{
	class GameObject;
	class LineRenderer;
	struct PerceptionConfig;

	enum class StimulusType : uint8_t
	{
		Sight,
		Hearing,
		Touch,
		Damage
	};
	REFLECT_EXTERN(StimulusType)

	struct StimulusResult
	{
		StimulusType Type;
		glm::vec3 Position{0.0f};
		float Strength = 0.0f;
		UUID Source{NullID};
	};

	struct StimulusContext
	{
		float DeltaTime;
		GameObject &Self;
		GameObject *Target;
		const PerceptionConfig &Config;
	};

	class BHIVE_API Stimulus
	{
	public:
		virtual ~Stimulus() = default;
		virtual void Update(const StimulusContext &context, std::vector<StimulusResult> &results) = 0;
		virtual Scope<Stimulus> Clone() const = 0;
		virtual void DrawDebug(const StimulusContext &, const std::vector<StimulusResult> &, LineRenderer &, int32_t) const {}
	};

	class BHIVE_API SightStimulus : public Stimulus
	{
	public:
		static constexpr StimulusType Type = StimulusType::Sight;

		void Update(const StimulusContext &context, std::vector<StimulusResult> &results) override;
		Scope<Stimulus> Clone() const override { return CreateScope<SightStimulus>(*this); }
		void DrawDebug(const StimulusContext &context, const std::vector<StimulusResult> &results, LineRenderer &lines, int32_t entityID) const override;

	private:
		bool CanSee(const StimulusContext &context) const;
		float mTimer = 0.0f;
		bool mCanSeeTarget = false;
	};

	class BHIVE_API NoiseStimulus : public Stimulus
	{
	public:
		static constexpr StimulusType Type = StimulusType::Hearing;

		void Update(const StimulusContext &context, std::vector<StimulusResult> &results) override;
		Scope<Stimulus> Clone() const override { return CreateScope<NoiseStimulus>(*this); }
		void DrawDebug(const StimulusContext &context, const std::vector<StimulusResult> &results, LineRenderer &lines, int32_t entityID) const override;

	private:
		uint64_t mLastNoiseID = 0;
	};

	class BHIVE_API TouchStimulus : public Stimulus
	{
	public:
		static constexpr StimulusType Type = StimulusType::Touch;

		void Update(const StimulusContext &context, std::vector<StimulusResult> &results) override;
		Scope<Stimulus> Clone() const override { return CreateScope<TouchStimulus>(*this); }
		void DrawDebug(const StimulusContext &context, const std::vector<StimulusResult> &results, LineRenderer &lines, int32_t entityID) const override;
	};

	class BHIVE_API DamageStimulus : public Stimulus
	{
	public:
		static constexpr StimulusType Type = StimulusType::Damage;

		void Report(float amount, const glm::vec3 &attackerPosition);
		void Update(const StimulusContext &context, std::vector<StimulusResult> &results) override;
		Scope<Stimulus> Clone() const override { return CreateScope<DamageStimulus>(*this); }

	private:
		std::vector<StimulusResult> mPending;
	};
} // namespace BHive
