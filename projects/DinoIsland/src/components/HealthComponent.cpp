#include "HealthComponent.h"

namespace DinoIsland
{
	void HealthComponent::SetHealth(float v)
	{
		mHealth = glm::clamp(v, 0.f, mMaxHealth);
	}

	void HealthComponent::SetMaxHealth(float v)
	{
		if (v <= 0)
			mMaxHealth = 0.01f;

		mMaxHealth = v;
		mHealth = mMaxHealth;
	}

	void HealthComponent::ApplyDamage(float damage)
	{
		mHealth = glm::clamp(mHealth - damage, 0.f, mMaxHealth);
	}

	void HealthComponent::Heal(float v)
	{
		mHealth = glm::clamp(mHealth + v, 0.f, mMaxHealth);
	}

} // namespace DinoIsland

RTTR_REGISTRATION
{
	BEGIN_REFLECT(DinoIsland::HealthComponent, "HealthComponent")
	REFLECT_CONSTRUCTOR()
	REFLECT_PROPERTY("Health", GetHealth, SetHealth)
	REFLECT_PROPERTY("MaxHealth", GetMaxHealth, SetMaxHealth);
}

REGISTER_COMPONENT_SERIALIZER(DinoIsland::HealthComponent);