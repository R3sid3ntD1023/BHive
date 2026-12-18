#include "ThumbnailCache.h"
#include "gfx/factories/TextureFactory.h"
#include "importers/TextureImporter.h"

namespace BHive
{

	void ThumbnailCache::RegisterIcon(const std::string &name, const std::filesystem::path &path)
	{
		mCache.insert_or_assign(name, path);
	}

	Ref<Texture2D> ThumbnailCache::Get(const std::string &name)
	{
		auto it = mCache.find(name);
		return it != mCache.end() ? GetFromPath(it->second) : nullptr;
	}

	Ref<Texture2D> ThumbnailCache::GetForAssetType(rttr::type type)
	{
		auto icon = mCache.find(type.get_name().to_string());
		if (icon != mCache.end())
			return GetFromPath(icon->second);

		auto best = rttr::type::get<void>();
		for (auto base : type.get_base_classes())
		{
			auto candidate = mCache.find(base.get_name().to_string());
			if (candidate != mCache.end() && (best == rttr::type::get<void>() || base.is_derived_from(best)))
			{
				best = base;
				icon = candidate;
			}
		}

		return icon != mCache.end() ? GetFromPath(icon->second) : nullptr;
	}

	Ref<Texture2D> ThumbnailCache::GetFromPath(const std::filesystem::path &path)
	{
		auto key = std::filesystem::absolute(path).lexically_normal();

		if (auto it = mLoadedIcons.find(key); it != mLoadedIcons.end())
			return it->second;

		auto texture = TextureImporter::FromFile(key);
		if (texture.Data.GetSize())
		{
			TextureImporter::Resize(texture, {64, 64});
			return mLoadedIcons.emplace(key, TextureFactory::Create2D(texture)).first->second;
		}
		return nullptr;
	}
} // namespace BHive