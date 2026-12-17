#include "WorldFactory.h"
#include "runtime/World.h"

namespace BHive
{
	rttr::type WorldFactory::GetAssetType() const { return rttr::type::get<World>(); }

	Ref<Asset> WorldFactory::CreateNew()
	{
		auto asset = CreateRef<World>();
		OnAssetCreated.invoke(asset);
		return asset;
	}

	REFLECT_FACTORY(WorldFactory)
} // namespace BHive
