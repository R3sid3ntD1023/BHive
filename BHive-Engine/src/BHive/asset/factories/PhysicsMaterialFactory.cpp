#include "physics/PhysicsMaterial.h"
#include "PhysicsMaterialFactory.h"

namespace BHive
{
	rttr::type PhysicsMaterialFactory::GetAssetType() const { return rttr::type::get<PhysicsMaterial>(); }

	Ref<Asset> PhysicsMaterialFactory::CreateNew()
	{
		auto pm = CreateRef<PhysicsMaterial>();
		OnAssetCreated.invoke(pm);
		return pm;
	}

	REFLECT_FACTORY(PhysicsMaterialFactory)
} // namespace BHive
