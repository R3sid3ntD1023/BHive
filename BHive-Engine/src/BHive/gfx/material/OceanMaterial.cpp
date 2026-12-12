#include "OceanMaterial.h"

namespace BHive
{
	OceanMaterial::OceanMaterial()
		: Material("OceanMaterial.glsl")
	{
		SetTexture("ShoreMap", {nullptr});
		SetParam("ShoreCenter", glm::vec2{0, 0});
		SetParam("ShoreExtent", 1.f);
		SetParam("WindDirection", glm::vec2{1, .5});
	}

	void OceanMaterial::SetShoreMap(AssetHandle<Texture> texture)
	{
		mShoreMap = texture;
		SetTexture("ShoreMap", {mShoreMap.Get()});
	}

	void OceanMaterial::SetCenter(const glm::vec2 &pos)
	{
		mShoreCenter = pos;
		SetParam("ShoreCenter", pos);
	}

	void OceanMaterial::SetShoreExtent(float extent)
	{
		mShoreExtent = extent;
		SetParam("ShoreExtent", extent);
	}

	void OceanMaterial::SetWindDirection(const glm::vec2 &dir)
	{
		mWindDirection = dir;
		SetParam("WindDirection", dir);
	}

	REFLECT(OceanMaterial)
	{
		BEGIN_REFLECT(OceanMaterial) REFLECT_CONSTRUCTOR();
		rttr::type::register_wrapper_converter_for_base_classes<Ref<OceanMaterial>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::OceanMaterial)