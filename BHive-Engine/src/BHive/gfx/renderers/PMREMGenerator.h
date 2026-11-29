#pragma once

#include "core/Core.h"

namespace BHive
{
	struct IRendererContext;
	class Texture2D;
	class TextureCube;

	struct PMREMSettings
	{
		uint32_t EnvironmentMapSize = 512;
		uint32_t PrefilterMapSize = 128;
		uint32_t PrefilterMipLevels = 8;
		uint32_t IrradianceSize = 32;
	};

	struct PMREMResult
	{
		Ref<TextureCube> Environment;
		Ref<TextureCube> Irradiance;
		Ref<TextureCube> PreFilter;

		bool IsValid() const { return Environment && Irradiance && PreFilter; }
	};

	struct FSkyBakeParameters
	{
		glm::vec3 SunDirection{1.0f, -1.0f, 0.0f};
		float Overcast = 0.3f;
		float Dark = 0.0f;
		float Flash = 10.0f;
		float Time = 0.0f;
	};

	class BHIVE_API PMREMGenerator
	{
	public:
		static void Initialize(const PMREMSettings &settings = {});

		static PMREMResult GenerateEnvironmentMaps(Ref<Texture2D> hdr);
		static PMREMResult GenerateEnvironmentMaps(const FSkyBakeParameters &parameters);

	private:
		static PMREMResult InitializeTextures();

	private:
		static inline PMREMSettings mSettings{};
	};

	class BHIVE_API BRDFLUTGenerator
	{
	public:
		static Ref<Texture2D> GenerateBRDFLUTMap(uint32_t size = 512);
	};
} // namespace BHive