#pragma once

#include "asset/AssetHandle.h"
#include "gfx/Color.h"
#include "runtime/Component.h"

namespace BHive
{
	class Sprite;

	struct BHIVE_API SpriteComponent : public Component
	{

		glm::vec2 Tiling{1, 1};

		glm::vec2 Size{1, 1};

		FColor Color = FColor::White;

		AssetHandle<Sprite> Sprite;

		SpriteComponent() = default;
		SpriteComponent(const SpriteComponent &other) = default;

		template <typename Ar>
		void Serialize(Ar &ar);

		void OnRender(const FComponentRenderContext &context) override;

		REFLECTABLE_CLASS(Component)
	};

	REFLECT_EXTERN(SpriteComponent)
} // namespace BHive