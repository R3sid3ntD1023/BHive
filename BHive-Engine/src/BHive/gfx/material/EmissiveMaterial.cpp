#include "EmissiveMaterial.h"

namespace BHive
{
	EmissiveMaterial::EmissiveMaterial()
		: Material("EmissiveMaterial.glsl")
	{

		SetParam("Emission", MaterialParam(mEmissionColor));
		SetTexture("EmissionMap", {});
	}

	IMaterial &EmissiveMaterial::SetEmissionColor(FColor color)
	{
		mEmissionColor = color;
		return SetParam("Emission", MaterialParam(mEmissionColor));
	}

	void EmissiveMaterial::SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture)
	{
		switch (type)
		{
		case EMaterialTextureType::Emission:
			SetTexture("EmissionMap", {texture});
			break;
		default:
			break;
		}
	}

	template <typename Ar>
	void EmissiveMaterial::Serialize(Ar &ar)
	{
		Material::Serialize(ar);
		ar(MAKE_NVP("Emission", mEmissionColor));
	}

	REFLECT(EmissiveMaterial)
	{
		BEGIN_REFLECT(EmissiveMaterial)
		REFLECT_PROPERTY(mEmissionColor)(META_DATA(EPropertyMetaData_HDR, true)) REFLECT_CONSTRUCTOR();
		rttr::type::register_wrapper_converter_for_base_classes<Ref<EmissiveMaterial>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::EmissiveMaterial)