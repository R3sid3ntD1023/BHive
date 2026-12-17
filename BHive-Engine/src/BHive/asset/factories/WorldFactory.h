#pragma once

#include "asset/Factory.h"

namespace BHive
{
	struct WorldFactory : public Factory
	{
		virtual Ref<Asset> CreateNew();
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		virtual bool CanCreateNew() const { return true; }

		virtual std::string GetDefaultAssetName() const { return "NewWorld"; }

		virtual std::string GetDisplayName() const { return "World"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(WorldFactory)

} // namespace BHive
