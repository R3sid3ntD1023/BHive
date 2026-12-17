#pragma once

#include "asset/Factory.h"

namespace BHive
{
	class AnimGraphFactory : public Factory
	{
	public:
		virtual Ref<Asset> CreateNew() override;
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		bool CanCreateNew() const { return true; }

		virtual std::string GetDefaultAssetName() const { return "NewAnimGraph"; }

		virtual std::string GetDisplayName() const { return "AnimGraph"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(AnimGraphFactory)
} // namespace BHive
