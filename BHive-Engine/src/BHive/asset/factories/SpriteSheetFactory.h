#pragma once

#include "asset/Factory.h"

namespace BHive
{
	class SpriteSheetFactory : public Factory
	{
	private:
		/* data */
	public:
		virtual Ref<Asset> CreateNew() override;
		rttr::type GetAssetType() const override;
		uint8_t GetCategory() const override { return 2; }

		virtual bool CanCreateNew() const { return true; }

		virtual std::string GetDefaultAssetName() const { return "NewSpriteSheet"; }

		virtual std::string GetDisplayName() const { return "SpriteSheet"; }

		REFLECTABLEV(Factory)
	};

	REFLECT_EXTERN(SpriteSheetFactory)

} // namespace BHive
