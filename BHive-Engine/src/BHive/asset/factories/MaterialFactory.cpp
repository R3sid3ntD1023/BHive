#include "gfx/material/Material.h"
#include "MaterialFactory.h"
#include "gfx/material/StandardMaterial.h"
#include "gfx/material/LambertMaterial.h"
#include "gfx/material/EmissiveMaterial.h"

namespace BHive
{
	rttr::type StandardMaterialFactory::GetAssetType() const { return rttr::type::get<StandardMaterial>(); }
	rttr::type LambertMaterialFactory::GetAssetType() const { return rttr::type::get<LambertMaterial>(); }
	rttr::type EmissiveMaterialFactory::GetAssetType() const { return rttr::type::get<EmissiveMaterial>(); }

	Ref<Asset> StandardMaterialFactory::CreateNew()
	{
		auto material = CreateRef<StandardMaterial>();
		OnAssetCreated.invoke(material);
		return material;
	}

	Ref<Asset> LambertMaterialFactory::CreateNew()
	{
		auto material = CreateRef<LambertMaterial>();
		OnAssetCreated.invoke(material);
		return material;
	}

	Ref<Asset> EmissiveMaterialFactory::CreateNew()
	{
		auto material = CreateRef<EmissiveMaterial>();
		OnAssetCreated.invoke(material);
		return material;
	}

	REFLECT_FACTORY(StandardMaterialFactory)
	REFLECT_FACTORY(LambertMaterialFactory)
	REFLECT_FACTORY(EmissiveMaterialFactory)
} // namespace BHive
