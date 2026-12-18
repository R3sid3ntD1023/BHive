#pragma once

#include "core/Core.h"

namespace BHive
{
	class Texture2D;

	class ThumbnailCache
	{
	public:
		ThumbnailCache() = default;

		void RegisterIcon(const std::string &name, const std::filesystem::path &path);
		Ref<Texture2D> Get(const std::string &name);
		Ref<Texture2D> GetForAssetType(rttr::type type);
		Ref<Texture2D> GetFromPath(const std::filesystem::path &path);

	private:
		std::unordered_map<std::string, std::filesystem::path> mCache;
		std::unordered_map<std::filesystem::path, Ref<Texture2D>> mLoadedIcons;
	};
} // namespace BHive
