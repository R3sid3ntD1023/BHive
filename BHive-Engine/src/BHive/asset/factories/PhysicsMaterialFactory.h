#pragma once

#include "asset/Factory.h"

namespace BHive
{
	class PhysicsMaterialFactory : public Factory
	{
	public:
		virtual Ref<Asset> CreateNew();
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		virtual bool CanCreateNew() const { return true; }

		virtual std::string GetDefaultAssetName() const { return "NewPhysicsMaterial"; }

		virtual std::string GetDisplayName() const { return "PhysicsMaterial"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(PhysicsMaterialFactory)
} // namespace BHive
