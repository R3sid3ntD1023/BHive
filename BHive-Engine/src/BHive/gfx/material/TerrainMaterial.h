#pragma once

#include "Material.h"
#include "gfx/renderers/PMREMGenerator.h"

namespace BHive
{
	class BHIVE_API TerrainMaterial : public Material
	{

	public:
		TerrainMaterial();

		void SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture) override {};

		std::vector<std::string> GetShaderDefinitions() const override { return {"MATERIAL_TERRAIN"}; }

		void Save(cereal::BinaryOutputArchive &ar) const override;

		void Load(cereal::BinaryInputArchive &ar) override;

		REFLECTABLEV(Material)
	};

	REFLECT_EXTERN(TerrainMaterial)

	class BHIVE_API SkyMaterial : public Material
	{
	public:
		SkyMaterial();

		void SetProcedural(bool enabled);

		bool IsProcedural() const { return mProcedural; }

		void RequestBake();

		bool ConsumeBakeRequest();

		void SetBakeParameters(const FSkyBakeParameters &parameters);

		const FSkyBakeParameters &GetBakeParameters() const { return mBakeParameters; }

		std::vector<std::string> GetShaderDefinitions() const override { return {"MATERIAL_SKY"}; }

		void Save(cereal::BinaryOutputArchive &ar) const override {};

		void Load(cereal::BinaryInputArchive &ar) override {};

		REFLECTABLEV(Material)

	private:
		bool mProcedural = false;
		bool mBakeRequested = false;
		FSkyBakeParameters mBakeParameters{};
	};
} // namespace BHive