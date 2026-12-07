#include "LambertMaterial.h"

namespace BHive
{
	LambertMaterial::LambertMaterial()
		: Material("LambertMaterial.glsl")
	{
		SetParam("DiffuseColor", MaterialParam(mDiffuseColor));
		SetParam("Emission", MaterialParam(mEmissionColor));
		SetTexture("DiffuseMap", {});
		SetTexture("EmissionMap", {});
	}

	LambertMaterial &LambertMaterial::SetDiffuseColor(FColor color)
	{
		mDiffuseColor = color;
		SetParam("DiffuseColor", MaterialParam(color));
		return *this;
	}

	LambertMaterial &LambertMaterial::SetEmissionColor(FColor color)
	{
		mEmissionColor = color;
		SetParam("Emission", MaterialParam(color));
		return *this;
	}

	void LambertMaterial::SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture)
	{
		switch (type)
		{
		case EMaterialTextureType::Diffuse:
		case EMaterialTextureType::Albedo:
			SetTexture("DiffuseMap", {texture});
			break;
		case EMaterialTextureType::Emission:
			SetTexture("EmissionMap", {texture});
		default:
			break;
		}
	}

	template <typename Ar>
	void LambertMaterial::Serialize(Ar &ar)
	{
		Material::Serialize(ar);
		ar(MAKE_NVP("Color", mDiffuseColor), MAKE_NVP("Emission", mEmissionColor));
	}

	REFLECT(LambertMaterial)
	{
		BEGIN_REFLECT(LambertMaterial)
		REFLECT_PROPERTY(mDiffuseColor)
		REFLECT_PROPERTY(mEmissionColor)
		REFLECT_CONSTRUCTOR();
		rttr::type::register_wrapper_converter_for_base_classes<Ref<LambertMaterial>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::LambertMaterial)