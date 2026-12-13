#pragma once

#include "core/Core.h"
#include "gfx/mesh/MeshData.h"
#include "importers/TextureImporter.h"
#include "asset/Asset.h"
#include "navigation/IWorldQuery.h"
#include "gfx/material/MaterialTable.h"

namespace BHive
{
	class Texture2D;
	class StaticMesh;

	struct FTerrainParameters
	{
		float MaxSlope = 75.0f;
		float WorldHalfSize = 500.0f;
		float Scale = 1.0f;
		uint32_t Resolution = 100u;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(MaxSlope), MAKE_NVP(WorldHalfSize), MAKE_NVP(Scale), MAKE_NVP(Resolution));
		}

		REFLECTABLE()
	};

	struct FShoreParameters
	{
		int32_t Size = 1024;
		glm::vec2 Center = {0, 0};
		float Extent = 1.f;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(Size), MAKE_NVP(Center), MAKE_NVP(Extent));
		}

		bool operator==(const FShoreParameters &rhs) const { return Size == rhs.Size && Center == rhs.Center && Extent == rhs.Extent; }
	};

	REFLECT_EXTERN(FTerrainParameters)

	struct FoilageData
	{
		AssetHandle<StaticMesh> Mesh;
		MaterialTable Materials;
		std::vector<FTransform> Placements;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(Mesh), MAKE_NVP(Materials), MAKE_NVP(Placements));
		}
	};

	class BHIVE_API TerrainAsset : public Asset
	{
	public:
		FTerrainParameters Parameters;
		glm::uvec2 HeightResolution;
		MemoryBlock<glm::vec4> WeightMaps;
		MemoryBlock<uint8_t> Holes;
		MemoryBlock<int16_t> Heights;
		std::vector<FoilageData> Foilage;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(Parameters), MAKE_NVP(HeightResolution), MAKE_NVP(Foilage), MAKE_NVP(Heights), MAKE_NVP(WeightMaps), MAKE_NVP(Holes));
		}

		REFLECTABLEV(Asset)
	};

	REFLECT_EXTERN(TerrainAsset)

	class BHIVE_API Terrain : public IWorldQuery
	{
	private:
		/* data */
	public:
		Terrain() = default;
		Terrain(Ref<TerrainAsset> asset);

		float Slope(float x, float z) const;

		float Height(float x, float z) const;

		float SampleHeightPixel(uint32_t x, uint32_t z) const;

		glm::vec3 Normal(float x, float z) const;

		bool IsWalkable(float x, float z) const;

		bool IsSlopeWalkable(float slope) const;

		uint32_t GetHalfSize() const override { return mAsset->Parameters.WorldHalfSize; }

		FMeshData BuildMesh();

		void GenerateShoreMap(const FShoreParameters &shoreParams);

		Ref<Texture2D> GetShoreMap() const { return mShoreMap; }

	private:
		Ref<TerrainAsset> mAsset;
		Ref<Texture2D> mShoreMap;
		FShoreParameters mShoreParameters;
	};

	class BHIVE_API TerrainImporter
	{
	public:
		static void Import(TerrainAsset &asset, const std::filesystem::path &path);
	};
} // namespace BHive