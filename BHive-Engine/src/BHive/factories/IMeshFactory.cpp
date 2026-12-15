#include "IMeshFactory.h"
#include "gfx/mesh/BaseMesh.h"
#include "importers/MeshImporter.h"
#include "importers/MeshImportResolver.h"
#include "gfx/animation/SkeletalAnimation.h"

namespace BHive
{
	Ref<Asset> MeshFactory::Import(const std::filesystem::path &path)
	{
		auto mesh = MeshImporter::Import(path);
		bool is_skeletal = mesh.Bones.Bones.size() > 0;
		bool has_animations = mesh.Animations.size() > 0;

		FMeshImportOptions options{};
		options.AssetPath = path;
		options.ImportAnimations = has_animations;
		options.ImportMaterials = true;
		options.MeshType = is_skeletal ? EMeshType::SkeletalMesh : EMeshType::StaticMesh;

		MeshImportResolver resolver(options);
		auto result = resolver.Resolve(mesh);

		for (auto t : result.Textures)
		{
			mImportedAssets.emplace_back(t);
		}

		for (auto m : result.Materials.GetAll())
		{
			mImportedAssets.emplace_back(m.Get());
		}

		if (result.Skeleton)
			mImportedAssets.emplace_back(result.Skeleton);

		for (auto a : result.Animations)
			mImportedAssets.emplace_back(a);

		return result.Mesh;
	}

	rttr::type MeshFactory::GetAssetType() const
	{
		return rttr::type::get<BaseMesh>();
	}
} // namespace BHive
