#pragma once

#include "asset/Asset.h"
#include "BackendMaterial.h"
#include "core/EnumAsByte.h"
#include "gfx/Color.h"
#include "gfx/Texture.h"
#include "MaterialEnumerations.h"

namespace BHive
{

	class BHIVE_API Material : public Asset, public IMaterial
	{
	public:
		enum class ESurfaceType : uint8_t
		{
			Opaque,
			Transparent,
			Additive
		};

	public:
		Material() = default;

		Material(const std::string &shaderProgramName);

		virtual ~Material() = default;

		template <typename T>
		IMaterial &SetParam(const std::string &name, const T &value) &
		{
			return SetParam(name, MaterialParam{value});
		}

		IMaterial &SetParam(const std::string &name, const MaterialParam &param) & override;

		IMaterial &SetTexture(const std::string &name, const TextureBinding &texture) & override;

		void SetTextureAsset(const std::string &name, AssetHandle<Texture> texture);

		virtual void SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture) {};

		IMaterial &SetSurfaceType(ESurfaceType surfaceType);

		template <typename Ar>
		void Serialize(Ar &ar);

		// virtual Ref<Material> Clone() const { return nullptr; }

		virtual bool ShouldCastShadows() const { return true; }

		MaterialSnapshot CreateSnapshot() const override;

		MaterialSnapshot CreateSnapshot(EShaderMeshType meshType) const override;

		virtual std::vector<std::string> GetShaderDefinitions() const { return {}; }

		ESurfaceType GetSurfaceType() const { return mSurfaceType; }

		virtual bool IsTransparent() const { return GetSurfaceType() == ESurfaceType::Transparent; }

		REFLECTABLEV(Asset)

	protected:
		std::string mShaderProgramName;

		ESurfaceType mSurfaceType = ESurfaceType::Opaque;

		MaterialBackend mBackendMaterial;

		std::unordered_map<std::string, AssetHandle<Texture>> mTextureHandles;
	};

	REFLECT_EXTERN(Material);

} // namespace BHive