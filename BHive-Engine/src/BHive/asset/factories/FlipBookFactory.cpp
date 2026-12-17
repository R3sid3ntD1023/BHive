#include "FlipBookFactory.h"
#include "gfx/sprite/FlipBook.h"

namespace BHive
{
	rttr::type FlipBookFactory::GetAssetType() const { return rttr::type::get<FlipBook>(); }

	Ref<Asset> FlipBookFactory::CreateNew()
	{
		auto fb = CreateRef<FlipBook>();
		OnAssetCreated.invoke(fb);
		return fb;
	}

	REFLECT_FACTORY(FlipBookFactory);

} // namespace BHive
