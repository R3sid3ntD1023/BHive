#pragma once

namespace BHive
{
	enum class ESurfaceType : uint8_t
	{
		Opaque,
		Transparent,
		Additive
	};

	enum class EMaterialTextureType : uint8_t
	{
		Unknown,
		Albedo,
		Diffuse,
		Normal,
		Metalness,
		Specular,
		Shininess,
		Roughness,
		Emission,
		Opacity,
		Height
	};

	enum class EMaterialShadingMode : uint8_t
	{
		Lambert,
		Standard
	};
} // namespace BHive