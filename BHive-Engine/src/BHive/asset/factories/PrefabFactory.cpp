#include "PrefabFactory.h"
#include "runtime/prefab/Prefab.h"

namespace BHive
{
	rttr::type PrefabFactory::GetAssetType() const { return rttr::type::get<Prefab>(); }

	Ref<Asset> PrefabFactory::CreateNew()
	{
		auto prefab = CreateRef<Prefab>();
		OnAssetCreated.invoke(prefab);
		return prefab;
	}

	REFLECT_FACTORY(PrefabFactory)
} // namespace BHive
