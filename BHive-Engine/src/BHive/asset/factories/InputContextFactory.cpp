#include "input/InputContext.h"
#include "InputContextFactory.h"

namespace BHive
{
	rttr::type InputContextFactory::GetAssetType() const { return rttr::type::get<InputContext>(); }

	Ref<Asset> InputContextFactory::CreateNew()
	{
		auto ic = CreateRef<InputContext>();
		OnAssetCreated.invoke(ic);
		return ic;
	}

	REFLECT_FACTORY(InputContextFactory)

} // namespace BHive
