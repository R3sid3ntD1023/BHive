#pragma once

#include "asset/Factory.h"

namespace BHive
{
	class InputContextFactory : public Factory
	{
	public:
		virtual Ref<Asset> CreateNew() override;
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		virtual bool CanCreateNew() const override { return true; }

		virtual std::string GetDefaultAssetName() const override { return "NewInputContext"; }

		virtual std::string GetDisplayName() const { return "InputContext"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(InputContextFactory)

} // namespace BHive
