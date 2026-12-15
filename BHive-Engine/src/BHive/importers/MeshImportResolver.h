#pragma once

#include "MeshImporter.h"
#include "core/core.h"
#include "gfx/material/MaterialTable.h"
#include "gfx/registries/Handles.h"

namespace BHive
{
	class Asset;
	class Texture;
	class Material;
	class Skeleton;
	class BaseMesh;
	class SkeletalAnimation;

	enum class EMeshType : uint8_t
	{
		StaticMesh,
		SkeletalMesh,
		SkeletalAnimation
	};

	struct FMeshImportOptions
	{
		std::filesystem::path AssetPath;
		EMeshType MeshType = EMeshType::StaticMesh;
		bool ImportMaterials = true;
		bool ImportAnimations = false;

		// skeleton to use if skeletal mesh
		Ref<Skeleton> Skeleton;

		// Materials to override if ImportMaterials is false
		MaterialTable OverrideMaterials;
	};

	class BHIVE_API MeshImportResolver
	{
	public:
		struct Result
		{
			Ref<BaseMesh> Mesh;
			std::vector<Ref<Texture>> Textures;
			MaterialTable Materials;
			Ref<Skeleton> Skeleton;
			std::vector<Ref<SkeletalAnimation>> Animations;
		};

	public:
		MeshImportResolver(const FMeshImportOptions &options);

		Result Resolve(const DecodedMesh &decodedMesh);

		void SetOptions(const FMeshImportOptions &options) { mOptions = options; };

	private:
		std::vector<Ref<SkeletalAnimation>> ResolveAnimations(const std::vector<DecodedAnimation> &animations);

		void ResolveMaterials(const std::vector<DecodedMaterial> &materials, Result &result, const std::filesystem::path &assetPath);
		Ref<Material> GetMaterialFromShadingMode(EMaterialShadingMode mode);

	private:
		FMeshImportOptions mOptions;
	};

} // namespace BHive