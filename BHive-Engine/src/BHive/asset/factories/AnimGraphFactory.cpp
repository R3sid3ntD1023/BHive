#include "AnimGraphFactory.h"
#include "runtime/animation/anim_graph/AnimGraph.h"

namespace BHive
{
	rttr::type AnimGraphFactory::GetAssetType() const { return rttr::type::get<AnimGraph>(); }

	Ref<Asset> AnimGraphFactory::CreateNew()
	{
		auto asset = CreateRef<AnimGraph>();
		OnAssetCreated.invoke(asset);
		return asset;
	}

	REFLECT_FACTORY(AnimGraphFactory);
} // namespace BHive
