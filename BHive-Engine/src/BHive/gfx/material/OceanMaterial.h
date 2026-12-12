#pragma once

#include "Material.h"

namespace BHive
{
	class BHIVE_API OceanMaterial : public Material
	{

	public:
		OceanMaterial();

		void SetShoreMap(AssetHandle<Texture> texture);

		void SetCenter(const glm::vec2 &pos);

		void SetShoreExtent(float extent);

		void SetWindDirection(const glm::vec2 &dir);

		void SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture) override {};

		std::vector<std::string> GetShaderDefinitions() const override { return {"MATERIAL_OCEAN"}; }

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			Material::Serialize(ar);
			ar(MAKE_NVP("WindDirection", mWindDirection), MAKE_NVP("Center", mShoreCenter), MAKE_NVP("Extent", mShoreExtent), MAKE_NVP("ShoreMap", mShoreMap));
			if (Ar::is_loading::value)
			{
				SetShoreMap(mShoreMap);
				SetCenter(mShoreCenter);
				SetShoreExtent(mShoreExtent);
				SetWindDirection(mWindDirection);
			}
		}

		REFLECTABLEV(Material)

	private:
		glm::vec2 mWindDirection;
		glm::vec2 mShoreCenter;
		float mShoreExtent;
		AssetHandle<Texture> mShoreMap;
	};

	REFLECT_EXTERN(OceanMaterial)
} // namespace BHive