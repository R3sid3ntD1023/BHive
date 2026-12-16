#include "Material.h"
#include "gfx/ShaderManager.h"
#include "gfx/renderers/Renderer.h"
#include "gfx/shader/Shader.h"

namespace BHive
{
	Material::Material(const std::string &shaderProgramName)
		: mShaderProgramName(shaderProgramName),
		  mBackendMaterial(shaderProgramName)
	{
	}

	IMaterial &Material::SetParam(const std::string &name, const MaterialParam &param) &
	{
		mBackendMaterial.SetParam(name, param);
		return *this;
	}

	IMaterial &Material::SetTexture(const std::string &name, const TextureBinding &texture) &
	{
		if (texture.Texture)
			mBackendMaterial.SetTexture(name, texture);
		else
			mBackendMaterial.SetTexture(name, TextureBinding{Renderer::Get().GetWhiteTexture(), texture.BaseMipLevel, texture.BaseArrayLayer});

		return *this;
	}

	void Material::SetTextureAsset(const std::string &name, AssetHandle<Texture2D> texture)
	{
		mTextures[name] = texture;
		SetTexture(name, TextureBinding{texture.Get()});
	}

	IMaterial &Material::SetSurfaceType(ESurfaceType surfaceType)
	{
		mSurfaceType = surfaceType;
		return *this;
	}

	MaterialSnapshot Material::CreateSnapshot() const
	{
		auto snapshot = mBackendMaterial.CreateSnapshot();
		snapshot.Flags = mFlags;
		return snapshot;
	}

	MaterialSnapshot Material::CreateSnapshot(EShaderMeshType meshType) const
	{
		auto snapshot = mBackendMaterial.CreateSnapshot();
		snapshot.Flags = mFlags;
		if (meshType == EShaderMeshType::None)
			return snapshot;

		auto definitions = GetShaderDefinitions();
		switch (meshType)
		{
		case EShaderMeshType::Static:
			definitions.emplace_back("MESH_STATIC");
			break;
		case EShaderMeshType::Skeletal:
			definitions.emplace_back("MESH_SKELETAL");
			definitions.emplace_back("SKINNING");
			break;
		case EShaderMeshType::None:
			break;
		}

		if (!definitions.empty())
		{
			auto variant = ShaderManager::GetVariant(mShaderProgramName, std::move(definitions));
			ASSERT(variant, "Failed to load shader variant for material {}", mShaderProgramName);
			snapshot.Shader = variant;
		}
		return snapshot;
	}

	template <typename Ar>
	void Material::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(MAKE_NVP("ShaderName", mShaderProgramName), MAKE_NVP("SurfaceType", mSurfaceType), MAKE_NVP("Textures", mTextures), MAKE_NVP("Flags", mFlags));
		if constexpr (Ar::is_loading::value)
		{
			mBackendMaterial = MaterialBackend(mShaderProgramName);
			for (const auto &[name, t] : mTextures)
				SetTexture(name, TextureBinding{t.Get()});
		}
	}

	REFLECT(ESurfaceType)
	{
		BEGIN_REFLECT(ESurfaceType, "SurfaceType");
		BEGIN_REFLECT_ENUM(ESurfaceType, "SurfaceType")(ENUM_VALUE(Opaque), ENUM_VALUE(Transparent), ENUM_VALUE(Additive));
	}

	REFLECT(EMaterialFlags)
	{
		BEGIN_REFLECT(EMaterialFlags, "MaterialFlags")(META_DATA(EPropertyFlags_BitFlags, true));
		BEGIN_REFLECT_ENUM(EMaterialFlags, "MaterialFlags")(ENUM_VALUE(None), ENUM_VALUE(DoubleSided));
	}

	REFLECT(Material)
	{
		BEGIN_REFLECT(Material)
		REFLECT_PROPERTY(mShaderProgramName) REFLECT_PROPERTY(mSurfaceType) REFLECT_PROPERTY(mFlags) REFLECT_PROPERTY(mTextures);

		rttr::type::register_wrapper_converter_for_base_classes<Ref<Material>>();
	}

} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::Material)