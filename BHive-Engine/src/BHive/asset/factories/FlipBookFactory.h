#pragma once

#include "asset/Factory.h"

namespace BHive
{
	class FlipBookFactory : public Factory
	{
	public:
		virtual Ref<Asset> CreateNew() override;
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		virtual bool CanCreateNew() const override { return true; }

		virtual std::string GetDefaultAssetName() const { return "NewFlipbook"; }

		virtual std::string GetDisplayName() const { return "Flipbook"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(FlipBookFactory)

} // namespace BHive
