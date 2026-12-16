#include "StandardMaterial.h"
#include "gfx/RenderCommand.h"
#include "gfx/Texture.h"

namespace BHive
{
	StandardMaterial::StandardMaterial()
		: Material("StandardMaterial.glsl")
	{
		SetAlbedo(FColor::White);
		SetEmission(FColor::Black);
		SetMetalness(0.0f);
		SetRoughness(1.f);
		SetOpacity(1.0f);
		SetDepthScale(1.0f);
		SetTiling({1.0f, 1.0f});
		SetFlags(EFlags::Shadows);
		SetTexture("DiffuseMap", {});
		SetTexture("MetalnessMap", {});
		SetTexture("RoughnessMap", {});
		SetTexture("EmissionMap", {});
		SetTexture("NormalMap", {});
		SetTexture("OpacityMap", {});

		mTextures.emplace("DiffuseMap", NullID);
		mTextures.emplace("MetalnessMap", NullID);
		mTextures.emplace("RoughnessMap", NullID);
		mTextures.emplace("EmissionMap", NullID);
		mTextures.emplace("NormalMap", NullID);
		mTextures.emplace("OpacityMap", NullID);
	}

	void StandardMaterial::SetAlbedo(FColor color)
	{
		mAlbedo = color;
		SetParam("Albedo", MaterialParam(color));
	}

	void StandardMaterial::SetEmission(FColor color)
	{
		mEmission = color;
		SetParam("Emission", MaterialParam(color));
	}

	void StandardMaterial::SetMetalness(float metalness)
	{
		mMetalness = metalness;
		SetParam("Metalness", MaterialParam(metalness));
	}

	void StandardMaterial::SetRoughness(float roughness)
	{
		mRoughness = roughness;
		SetParam("Roughness", MaterialParam(roughness));
	}

	void StandardMaterial::SetOpacity(float opacity)
	{
		mOpacity = opacity;
		SetParam("Opacity", MaterialParam(opacity));
	}

	void StandardMaterial::SetDepthScale(float depthScale)
	{
		mDepthScale = depthScale;
		// SetParam("DepthScale", MaterialParam(depthScale));
	}

	void StandardMaterial::SetTiling(glm::vec2 tiling)
	{
		mTiling = tiling;
		SetParam("Tiling", MaterialParam(tiling));
	}

	void StandardMaterial::SetFlags(EFlags flags)
	{
		mFlags = flags;
		SetParam("Flags", MaterialParam((uint32_t)flags));
	}

	IMaterial &StandardMaterial::SetTexture(const std::string &name, const TextureBinding &texture) &
	{
		Material::SetTexture(name, texture);
		if (name == "NormalMap")
		{
			SetParam("HasNormalMap", MaterialParam(texture.Texture != nullptr));
		}

		return *this;
	}

	void StandardMaterial::SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture)
	{

		switch (type)
		{
		case EMaterialTextureType::Albedo:
			SetTexture("DiffuseMap", {texture});
			break;
		case EMaterialTextureType::Normal:
			SetTexture("NormalMap", {texture});
			break;
		case EMaterialTextureType::Metalness:
			SetTexture("MetalnessMap", {texture});
			break;
		case EMaterialTextureType::Roughness:
			SetTexture("RoughnessMap", {texture});
			break;
		case EMaterialTextureType::Emission:
			SetTexture("EmissionMap", {texture});
			break;
		case EMaterialTextureType::Opacity:
			SetTexture("OpacityMap", {texture});
			break;
		default:
			break;
		}
	}

	template <typename Ar>
	void StandardMaterial::Serialize(Ar &ar)
	{
		Material::Serialize(ar);
		ar(MAKE_NVP(mAlbedo), MAKE_NVP(mEmission), MAKE_NVP(mMetalness), MAKE_NVP(mRoughness), MAKE_NVP(mOpacity), MAKE_NVP(mDepthScale), MAKE_NVP(mTiling), MAKE_NVP(mFlags));
	}

	bool StandardMaterial::ShouldCastShadows() const
	{
		return (mFlags & CastShadows) != 0;
	}

	REFLECT(StandardMaterial::EFlags)
	{
		BEGIN_REFLECT_ENUM(StandardMaterial::EFlags)(ENUM_VALUE(CastShadows), ENUM_VALUE(ReceiveShadows), ENUM_VALUE(DiaElectric), ENUM_VALUE(Shadows));
	}

	REFLECT(StandardMaterial)
	{
		BEGIN_REFLECT(StandardMaterial)
		REFLECT_CONSTRUCTOR()
		REFLECT_PROPERTY("Albedo", GetAlbedo, SetAlbedo)
		REFLECT_PROPERTY("Metalness", GetMetalness, SetMetalness)(META_DATA(EPropertyMetaData_Max, 1.0f))(
			META_DATA(EPropertyMetaData_Min, 0.0f)
		)REFLECT_PROPERTY("Roughness", GetRoughness, SetRoughness)(META_DATA(EPropertyMetaData_Max, 1.0f))(META_DATA(EPropertyMetaData_Min, 0.0f))
			REFLECT_PROPERTY("Emission", GetEmission, SetEmission)(
				META_DATA(EPropertyMetaData_HDR, true)
			) REFLECT_PROPERTY("Opacity", GetOpacity, SetOpacity)(META_DATA(EPropertyMetaData_Max, 1.0f))(META_DATA(EPropertyMetaData_Min, 0.0f))REFLECT_PROPERTY("Tiling", mTiling)
				REFLECT_PROPERTY("DepthScale", mDepthScale) REFLECT_PROPERTY("Flags", mFlags)(META_DATA(EPropertyFlags_BitFlags, true));

		rttr::type::register_wrapper_converter_for_base_classes<Ref<StandardMaterial>>();
	}

} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::StandardMaterial)