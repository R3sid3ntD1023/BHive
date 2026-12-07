#pragma once

#include "Material.h"

namespace BHive
{

	class BHIVE_API EmissiveMaterial : public Material
	{

	public:
		EmissiveMaterial();

		IMaterial &SetEmissionColor(FColor color);

		void SetTextureFromType(EMaterialTextureType type, Ref<Texture> texture) override;

		std::vector<std::string> GetShaderDefinitions() const override { return {"MATERIAL_EMISSIVE"}; }

		template <typename Ar>
		void Serialize(Ar &ar);

		REFLECTABLEV(Material)

	private:
		FColor mEmissionColor = FColor::Black;
	};

	REFLECT_EXTERN(EmissiveMaterial)
} // namespace BHive