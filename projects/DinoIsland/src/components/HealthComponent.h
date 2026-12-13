#pragma once

#include "DinoIsland_Export.h"
#include "runtime/Component.h"

namespace DinoIsland
{
	struct DINOISLAND_API HealthComponent : public BHive::Component
	{

		void SetHealth(float v);

		void SetMaxHealth(float v);

		float GetRatio() const { return mHealth / mMaxHealth; }

		void ApplyDamage(float damage);

		void Heal(float v);

		float GetHealth() const { return mHealth; }

		float GetMaxHealth() const { return mMaxHealth; }

		bool IsAlive() const { return mHealth > 0; }

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP("Health", mHealth), MAKE_NVP("MaxHealth", mMaxHealth));
		}

		REFLECTABLEV(BHive::Component);

	private:
		float mHealth = 100.f;
		float mMaxHealth = 100.0f;
	};

} // namespace DinoIsland