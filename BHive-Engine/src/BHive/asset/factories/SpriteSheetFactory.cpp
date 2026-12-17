#include "gfx/sprite/SpriteSheet.h"
#include "SpriteSheetFactory.h"

namespace BHive
{
	rttr::type SpriteSheetFactory::GetAssetType() const { return rttr::type::get<SpriteSheet>(); }

	Ref<Asset> SpriteSheetFactory::CreateNew()
	{
		auto ss = CreateRef<SpriteSheet>();
		OnAssetCreated.invoke(ss);
		return ss;
	}

	REFLECT_FACTORY(SpriteSheetFactory)
} // namespace BHive
