#pragma once

#include "asset/Factory.h"

namespace BHive
{
	struct PrefabFactory : public Factory
	{
		virtual Ref<Asset> CreateNew() override;
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		virtual bool CanCreateNew() const { return true; }

		virtual std::string GetDefaultAssetName() const { return "NewPrefab"; }

		virtual std::string GetDisplayName() const { return "Prefab"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(PrefabFactory)

} // namespace BHive
