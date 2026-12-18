#include "EditorContentBrowser.h"
#include "ThumbnailCache.h"
#include "asset/AssetContextMenuRegistry.h"
#include "asset/AssetManager.h"
#include "asset/EditorAssetManager.h"
#include "asset/FAssetContextMenu.h"
#include "asset/FactoryRegistry.h"
#include "core/subsystem/subsystem.h"
#include "gfx/Texture.h"
#include "importers/TextureImporter.h"
#include "project/Project.h"

namespace BHive
{
	template <typename T>
	void FinishCreateAsset(const std::string &name, const std::filesystem::path &path, Ref<Asset> asset)
	{
		if (!asset)
			return;

		auto manager = AssetManager::GetAssetManager<EditorAssetManager>();
		if (manager)
		{
			auto rel = Project::GetResourceRelativePath(path);
			manager->RegisterExternalAsset(asset, (rel / name).string());
		}
	}

	template <typename T>
	EditorContentBrowser<T>::EditorContentBrowser<T>(const std::filesystem::path &directory)
		: ImContentBrowserWindow(directory)
	{
	}

	template <typename T>
	void EditorContentBrowser<T>::OnImportAsset(const std::filesystem::path &directory, const std::filesystem::path &relative)
	{
		auto manager = AssetManager::GetAssetManager<T>();
		if (manager)
			manager->ImportAsset(directory / relative);
	}

	template <typename T>
	void EditorContentBrowser<T>::OnDeleteAsset(const std::filesystem::path &path)
	{
		auto relative = Project::GetResourceRelativePath(path);
		auto manager = AssetManager::GetAssetManager<T>();
		manager->RemoveAsset(relative);

		std::error_code error;
		std::filesystem::remove(path, error);
		if (error)
		{
			LOG_ERROR("EditorContentBrower::DeleteAsset {}", error.message());
		}
	}

	template <typename T>
	void EditorContentBrowser<T>::RenameAsset(const std::filesystem::path &_old, const std::filesystem::path &_new, const std::filesystem::recursive_directory_iterator &it)
	{
		auto relative_old = Project::GetResourceRelativePath(_old);
		auto relative_new = Project::GetResourceRelativePath(_new);

		if (auto manager = AssetManager::GetAssetManager<T>())
		{
			manager->RenameAsset(relative_old, relative_new);

			for (auto &entry : it)
			{
				auto entry_relative = Project::GetResourceRelativePath(entry);
				auto new_relative = Project::GetResourceRelativePath(_new / entry.path().filename());

				manager->RenameAsset(entry_relative, new_relative);
			}
		}
	}

	template <typename T>
	void EditorContentBrowser<T>::OnRenameAsset(const std::filesystem::path &old_path, const std::filesystem::path &new_path)
	{
		if (std::filesystem::exists(new_path))
		{
			return;
		}

		std::filesystem::recursive_directory_iterator old_entries;
		if (std::filesystem::is_directory(old_path))
			old_entries = std::filesystem::recursive_directory_iterator(old_path);

		std::error_code error;
		std::filesystem::rename(old_path, new_path, error);

		if (error)
		{
			LOG_ERROR("EditorAssetManager RenameAsset({}, {}) ERROR: {}", old_path.string(), new_path.string(), error.message());
			return;
		}

		RenameAsset(old_path, new_path, old_entries);

		LOG_TRACE("Renamed Asset({}, {})", old_path.string(), new_path.string());
	}

	template <typename T>
	void EditorContentBrowser<T>::OnReimportAsset(const std::filesystem::path &path)
	{
		auto manager = AssetManager::GetAssetManager<T>();
		if (!manager)
			return;

		auto handle = manager->GetHandle(Project::GetResourceRelativePath(path));
		if (!handle)
		{
			const auto source_path = std::filesystem::absolute(path).lexically_normal();
			for (const auto &[asset_handle, metadata] : manager->GetAssetRegistry())
			{
				if (!metadata.SourcePath.empty() && std::filesystem::absolute(metadata.SourcePath).lexically_normal() == source_path)
				{
					handle = asset_handle;
					break;
				}
			}
		}

		if (handle)
			manager->ReimportAsset(handle);
	}

	template <typename T>
	void EditorContentBrowser<T>::OnAssetContextMenu(const std::filesystem::path &path)
	{
		auto relative = Project::GetResourceRelativePath(path);
		auto manager = AssetManager::GetAssetManager<T>();
		auto meta_data = manager->GetMetaData(relative);
		auto menu = AssetContextMenuRegistry::Get().GetAssetMenu(meta_data.Type);

		if (menu && manager)
		{
			auto handle = manager->GetHandle(relative);
			if (handle)
				menu->OnAssetContext(handle);
		}
	}

	template <typename T>
	void EditorContentBrowser<T>::OnAssetDoubleClicked(const std::filesystem::path &path)
	{
		auto relative = Project::GetResourceRelativePath(path);
		auto manager = AssetManager::GetAssetManager<T>();
		auto meta_data = manager->GetMetaData(relative);
		auto menu = AssetContextMenuRegistry::Get().GetAssetMenu(meta_data.Type);

		if (menu)
		{
			auto handle = manager->GetHandle(relative);
			if (handle)
				menu->OnAssetOpen(handle);
		}
	}

	template <typename T>
	bool EditorContentBrowser<T>::IsAssetValid(const std::filesystem::path &path) const
	{
		auto relative = Project::GetResourceRelativePath(path);
		auto manager = AssetManager::GetAssetManager<T>();
		auto handle = manager->GetHandle(relative);
		return manager->IsAssetHandleValid(handle);
	}

	template <typename T>
	void EditorContentBrowser<T>::OnCreateAsset(const std::filesystem::path &directory, const Ref<Factory> &factory)
	{

		if (factory->CanCreateNew())
		{
			factory->OnAssetCreated.bind([=](Ref<Asset> asset) { FinishCreateAsset<T>(factory->GetDefaultAssetName(), directory, asset); });
			factory->CreateNew();
		}
	}

	template <typename T>
	Ref<Texture2D> EditorContentBrowser<T>::OnGetIcon(const std::filesystem::path &path)
	{
		auto &thumbnail_cache = GetSubSystem<ThumbnailCache>();
		Ref<Texture2D> texture;

		auto asset_manager = AssetManager::GetAssetManager<EditorAssetManager>();
		if (asset_manager)
		{
			auto relative = Project::GetResourceRelativePath(path);
			auto handle = asset_manager->GetHandle(relative);
			if (auto type = AssetManager::GetAssetType(handle))
			{
				texture = thumbnail_cache.GetForAssetType(type);
				if (!texture)
					texture = thumbnail_cache.Get("File");
			}
		}

		if (!texture)
		{
			if (std::filesystem::is_directory(path))
			{
				bool is_empty = std::filesystem::is_empty(path);
				return thumbnail_cache.Get(is_empty ? "FolderIconEmpty" : "FolderIcon");
			}

			auto ext = path.extension().string();

			if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
			{
				texture = thumbnail_cache.GetFromPath(path);
			}

			if (!texture)
				texture = thumbnail_cache.Get("Invalid");
		}

		return texture;
	}

	template <typename T>
	void EditorContentBrowser<T>::OnCreateAssetMenu()
	{
		ImContentBrowserWindow::OnCreateAssetMenu();

		auto &registry = FactoryRegistry::Get();
		auto &factories = registry.GetFactories();

		for (auto &factory : factories)
		{
			if (!factory->CanCreateNew())
				continue;

			auto name = std::format("Create {}", factory->GetDisplayName());

			if (ImGui::Selectable(name.c_str()))
			{
				OnCreateAsset(CurrentDirectory(), factory);
			}
		}
	}

} // namespace BHive
