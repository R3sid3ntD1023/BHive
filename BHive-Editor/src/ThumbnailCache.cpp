#include "ThumbnailCache.h"
#include "importers/TextureImporter.h"
#include "asset/EditorAssetManager.h"

namespace BHive
{

	ThumbnailCache::ThumbnailCache()
	{
		for (const char *icon_name : {
				 "DirectoryIcon", "FileIcon", "PauseButton", "PlayButton", "SimulateButton", "StepButton", "StopButton",
				 "animation", "empty_folder", "font", "graph", "invalid", "material", "non_empty_folder", "pointlight",
				 "skeletal_mesh", "skeleton", "static_mesh", "texture_2d", "texture_cube", "world"})
		{
			auto path = std::filesystem::path(EDITOR_RESOURCE_PATH) / "icons" / (std::string(icon_name) + ".png");
			mIconCache.emplace(icon_name, TextureLoader::Import(path));
		}

		// asset icons
		mAssetIconCache["BDRFMaterial"] = GetIcon("material");
		mAssetIconCache["StaticMesh"] = GetIcon("static_mesh");
		mAssetIconCache["SkeletalMesh"] = GetIcon("skeletal_mesh");
		mAssetIconCache["Skeleton"] = GetIcon("skeleton");
		mAssetIconCache["SkeletalAnimation"] = GetIcon("animation");
		mAssetIconCache["Texture2D"] = GetIcon("texture_2d");
		mAssetIconCache["TextureCube"] = GetIcon("texture_cube");
		mAssetIconCache["Font"] = GetIcon("font");
		mAssetIconCache["World"] = GetIcon("world");
		mAssetIconCache["AnimGraph"] = GetIcon("graph");

		mAssetIconCache["PointLight"] = GetIcon("pointlight");
	}

	const Ref<Texture2D> &ThumbnailCache::Get(const std::filesystem::path &path)
	{
		auto name = path.filename().string();

		if (mCache.contains(name))
			return mCache.at(name);

		auto texture = TextureLoader::Import(path, {.mWidth = 64, .mHeight = 64});
		mCache.emplace(name, texture);

		return mCache.at(name);
	}

	const Ref<Texture2D> &ThumbnailCache::GetIcon(const std::string &icon_name) const
	{
		return mIconCache.at(icon_name);
	}

	const Ref<Texture2D> &ThumbnailCache::GetAssetIcon(const std::string &type_name)
	{
		return mAssetIconCache[type_name];
	}
} // namespace BHive