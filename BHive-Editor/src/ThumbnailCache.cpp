#include "ThumbnailCache.h"
#include "asset/EditorAssetManager.h"
#include "gfx/factories/TextureFactory.h"
#include "importers/TextureImporter.h"

namespace BHive
{

	ThumbnailCache::ThumbnailCache()
	{
		mCache["FolderIcon"] = EDITOR_RESOURCE_PATH "icons/non_empty_folder.png";
		mCache["FolderIconEmpty"] = EDITOR_RESOURCE_PATH "icons/empty_folder.png";
		mCache["Invalid"] = EDITOR_RESOURCE_PATH "icons/invalid.png";
		mCache["PlayIcon"] = EDITOR_RESOURCE_PATH "icons/PlayButton.png";
		mCache["PauseIcon"] = EDITOR_RESOURCE_PATH "icons/PauseButton.png";
		mCache["StepIcon"] = EDITOR_RESOURCE_PATH "icons/StepButton.png";
		mCache["StopIcon"] = EDITOR_RESOURCE_PATH "icons/StopButton.png";

		// asset icons
		mCache["Material"] = EDITOR_RESOURCE_PATH "icons/material.png";
		mCache["StaticMesh"] = EDITOR_RESOURCE_PATH "icons/static_mesh.png";
		mCache["SkeletalMesh"] = EDITOR_RESOURCE_PATH "icons/skeletal_mesh.png";
		mCache["Skeleton"] = EDITOR_RESOURCE_PATH "icons/skeleton.png";
		mCache["SkeletalAnimation"] = EDITOR_RESOURCE_PATH "icons/animation.png";
		mCache["Texture2D"] = EDITOR_RESOURCE_PATH "icons/texture_2d.png";
		mCache["World"] = EDITOR_RESOURCE_PATH "icons/world.png";
		mCache["AnimGraph"] = EDITOR_RESOURCE_PATH "icons/graph.png";

		mCache["PointLight"] = EDITOR_RESOURCE_PATH "icons/pointlight.png";
	}

	Ref<Texture2D> ThumbnailCache::Get(const std::string &name)
	{
		return GetFromPath(name);
	}

	Ref<Texture2D> ThumbnailCache::GetFromPath(const std::filesystem::path &path)
	{
		auto name = path.filename().string();
		auto hash = std::hash<std::string>{}(name);

		if (mLoadedIcons.contains(hash))
			return mLoadedIcons.at(hash);

		auto imp = path.is_absolute() ? path : mCache[name];
		auto texture = TextureImporter::FromFile(imp);
		if (texture.Data.GetSize())
		{
			TextureImporter::Resize(texture, {64, 64});
			mLoadedIcons.emplace(hash, TextureFactory::Create2D(texture));
			return mLoadedIcons.at(hash);
		}
		return nullptr;
	}
} // namespace BHive