#include "EditorAssetManager.h"
#include "Factory.h"
#include "FactoryRegistry.h"

namespace BHive
{
	namespace
	{
		std::filesystem::path NormalizePath(const std::filesystem::path &path)
		{
			return std::filesystem::absolute(path).lexically_normal();
		}

		std::filesystem::path NormalizeAssetPath(const std::filesystem::path &path, const std::filesystem::path &directory)
		{
			return NormalizePath(path.is_absolute() ? path : directory / path);
		}
	} // namespace

	EditorAssetManager::EditorAssetManager(const std::filesystem::path &directory)
		: mDirectory(directory)
	{

		Deserialize();
	}

	EditorAssetManager::~EditorAssetManager()
	{
		LOG_TRACE("EditorAssetManager Destructor Called");
	}

	void EditorAssetManager::RegisterAsset(Ref<Asset> asset, const std::string &name, const UUID &handle)
	{
		FAssetMetaData metadata{};
		metadata.Handle = handle;
		metadata.Type = asset->get_type();
		metadata.Name = name;
		metadata.SourcePath = "";
		metadata.SourceTimeStamp = 0;

		mAssetRegistry[handle] = metadata;
		mMemoryAssets[handle] = asset;
		asset->mHandle = handle;
	}

	UUID EditorAssetManager::RegisterExternalAsset(Ref<Asset> asset, const std::string &name)
	{
		const auto key = NormalizeAssetPath(GetAssetPath(name), GetDirectory());
		if (auto it = mPathToHandle.find(key); it != mPathToHandle.end())
		{
			if (mAssetRegistry.contains(it->second))
				return it->second;
		}

		UUID handle{};
		FAssetMetaData metadata{};
		metadata.Handle = handle;
		metadata.Type = asset->get_type();
		metadata.Name = name;
		metadata.SourcePath = "";
		metadata.SourceTimeStamp = 0;

		mAssetRegistry[handle] = metadata;
		mLoadedAssets[handle] = asset;
		asset->mHandle = handle;

		mPathToHandle[key] = handle;
		Serialize(metadata);

		return handle;
	}

	Ref<Asset> EditorAssetManager::GetAsset(UUID handle)
	{

		if (!IsAssetHandleValid(handle))
			return nullptr;

		if (mMemoryAssets.contains(handle))
		{
			return mMemoryAssets.at(handle);
		}
		else
		{
			if (IsAssetLoaded(handle))
			{
				return mLoadedAssets.at(handle);
			}
			else
			{
				const FAssetMetaData &metadata = GetMetaData(handle);

				auto path = GetAssetPath(metadata);
				auto type = metadata.Type;
				if (auto asset = mAssetSerializer.Import(path, type))
				{
					return mLoadedAssets[handle] = asset;
				}
			}
		}

		LOG_ERROR("Failed to load asset {}", handle.ToString());
		return nullptr;
	}

	bool EditorAssetManager::IsAssetHandleValid(UUID handle) const
	{
		return (bool)handle && mAssetRegistry.contains(handle);
	}

	bool EditorAssetManager::IsAssetLoaded(UUID handle) const
	{
		bool loaded = mLoadedAssets.contains(handle);
		return loaded;
	}

	rttr::type EditorAssetManager::GetAssetType(UUID handle) const
	{
		if (!IsAssetHandleValid(handle))
			return InvalidType;

		return mAssetRegistry.at(handle).Type;
	}

	UUID EditorAssetManager::ImportAsset(const std::filesystem::path &sourcePath)
	{
		auto sourceKey = NormalizePath(sourcePath);
		auto importPath = sourcePath.is_absolute() ? sourcePath : std::filesystem::relative(sourcePath, GetDirectory());
		auto name = importPath.stem().string();
		auto ext = importPath.extension().string();
		auto directory = GetDirectory() / name;
		auto assetPath = directory / (name + ".asset");
		auto timeStamp = std::filesystem::last_write_time(sourceKey).time_since_epoch().count();

		if (mSourcePathToHandle.contains(sourceKey))
			return mSourcePathToHandle.at(sourceKey);

		auto factory = FactoryRegistry::Get().Find(ext);
		if (!factory)
			return NullID;

		auto asset = factory->Import(importPath);
		if (!asset)
			return NullID;

		uint32_t i = 0;
		for (auto &asset : factory->GetOtherCreatedAssets())
		{
			if (!asset)
				continue;

			auto type = asset->get_type();
			std::string subName = name + "/" + std::format("{}_[{}]_{}", name, type.get_name().data(), i);
			auto file = GetAssetPath(subName);

			if (mAssetSerializer.Export(asset, file))
			{
				auto h = asset->mHandle = UUID();

				FAssetMetaData metadata{};
				metadata.Handle = h;
				metadata.Type = type;
				metadata.Name = subName;
				metadata.SourcePath = sourceKey;
				metadata.SourceTimeStamp = timeStamp;

				mAssetRegistry[h] = metadata;
				mLoadedAssets[h] = asset;
				mPathToHandle[NormalizeAssetPath(file, GetDirectory())] = h;

				Serialize(metadata);
			}
			i++;
		}

		if (mAssetSerializer.Export(asset, GetAssetPath(name + "/" + name)))
		{
			auto handle = asset->mHandle = UUID();

			FAssetMetaData metadata{};
			metadata.Handle = handle;
			metadata.Type = asset->get_type();
			metadata.Name = name + "/" + name;
			metadata.SourcePath = sourceKey;
			metadata.SourceTimeStamp = timeStamp;

			mAssetRegistry[handle] = metadata;
			mLoadedAssets[handle] = asset;
			mPathToHandle[NormalizeAssetPath(assetPath, GetDirectory())] = handle;
			mSourcePathToHandle[sourceKey] = handle;

			Serialize(metadata);
			return handle;
		}

		return NullID;
	}

	std::vector<UUID> EditorAssetManager::GetAdditionalAssetHandles(UUID handle) const
	{
		std::vector<UUID> handles;
		auto it = mAssetRegistry.find(handle);
		if (it == mAssetRegistry.end())
			return handles;

		for (const auto &[id, metadata] : mAssetRegistry)
		{
			auto &parent = GetMetaData(handle);
			if (metadata.SourcePath == parent.SourcePath && metadata.Handle != handle)
				handles.push_back(id);
		}

		return handles;
	}

	void EditorAssetManager::ExportAsset(Ref<Asset> asset, const std::string &filename)
	{
		auto path = GetDirectory() / filename;
		if (AssetSerializer::Export(asset, path))
			LOG_INFO("EditorAssetManager - Exported Asset {}", path);
	}

	void EditorAssetManager::ReimportAsset(UUID handle)
	{
		auto &metaData = GetMetaData(handle);
		auto factory = FactoryRegistry::Get().Find(metaData.Type);
		if (!factory)
			return;

		auto asset = factory->Import(metaData.SourcePath);

		if (mAssetSerializer.Export(asset, GetAssetPath(metaData)))
		{
			auto currentTimestamp = std::filesystem::last_write_time(metaData.SourcePath).time_since_epoch().count();
			metaData.SourceTimeStamp = currentTimestamp;
			Serialize(metaData);
		}

		for (auto &a : factory->GetOtherCreatedAssets())
		{
			std::filesystem::path subName = metaData.Name + "_" + a->get_type().get_name() + ".asset";
			auto meta = GetMetaData(subName);

			if (mAssetSerializer.Export(a, GetAssetPath(meta.Name)))
			{
				Serialize(meta);
			}
		}
	}

	bool EditorAssetManager::RemoveAsset(UUID handle)
	{
		if (mAssetRegistry.contains(handle))
		{
			auto &metaData = GetMetaData(handle);
			auto metaPath = GetMetaDataPath(metaData);
			auto assetPath = GetAssetPath(metaData);

			if (std::filesystem::remove(metaPath) && std::filesystem::remove(assetPath))
			{
				if (!metaData.SourcePath.empty())
					mSourcePathToHandle.erase(NormalizePath(metaData.SourcePath));
				mPathToHandle.erase(NormalizeAssetPath(assetPath, GetDirectory()));
				mAssetRegistry.erase(handle);

				return true;
			}
		}

		if (mLoadedAssets.contains(handle))
		{
			mLoadedAssets.erase(handle);
			return true;
		}

		return false;
	}

	bool EditorAssetManager::RemoveAsset(const std::filesystem::path &path)
	{
		auto handle = GetHandle(path);
		if (!handle)
			return false;

		return RemoveAsset(handle);
	}

	bool EditorAssetManager::RenameAsset(const std::filesystem::path &old_, const std::filesystem::path &new_)
	{
		auto &metadata = GetMetaData(old_);
		if (!metadata)
			return false;

		metadata.Name = new_.stem().string();

		Serialize(metadata);

		return true;
	}

	const FAssetMetaData &EditorAssetManager::GetMetaData(UUID handle) const
	{
		static FAssetMetaData sNullMetaData;
		if (mAssetRegistry.contains(handle))
		{
			return mAssetRegistry.at(handle);
		}

		return sNullMetaData;
	}

	FAssetMetaData &EditorAssetManager::GetMetaData(UUID handle)
	{
		static FAssetMetaData sNullMetaData;
		if (mAssetRegistry.contains(handle))
		{
			return mAssetRegistry.at(handle);
		}

		return sNullMetaData;
	}

	const FAssetMetaData &EditorAssetManager::GetMetaData(const std::filesystem::path &file) const
	{
		static FAssetMetaData sNullMetaData;

		auto key = NormalizeAssetPath(file, GetDirectory());
		if (mPathToHandle.contains(key); auto handle = mPathToHandle.at(key))
		{
			return mAssetRegistry.at(handle);
		}

		return sNullMetaData;
	}

	FAssetMetaData &EditorAssetManager::GetMetaData(const std::filesystem::path &file)
	{
		static FAssetMetaData sNullMetaData;

		auto key = NormalizeAssetPath(file, GetDirectory());
		if (mPathToHandle.contains(key); auto handle = mPathToHandle.at(key))
		{
			return mAssetRegistry.at(handle);
		}

		return sNullMetaData;
	}

	UUID EditorAssetManager::GetHandle(const std::filesystem::path &file) const
	{
		auto key = NormalizeAssetPath(file, GetDirectory());
		if (mPathToHandle.contains(key))
		{
			return mPathToHandle.at(key);
		}

		return NullID;
	}

	const std::filesystem::path &EditorAssetManager::GetFilePath(UUID handle) const
	{
		return GetAssetPath(GetMetaData(handle));
	}

	void EditorAssetManager::Serialize(const FAssetMetaData &metaData) const
	{
		try
		{
			auto path = GetMetaDataPath(metaData);
			std::filesystem::create_directories(path.parent_path());
			std::ofstream out(path, std::ios::out);
			if (!out)
				return;

			{
				cereal::JSONOutputArchive ar(out);
				ar(MAKE_NVP("MetaData", metaData));
			}
			out.close();
			if (!out)
				return;
		}
		catch (std::exception &e)
		{
			LOG_ERROR("EditorAssetManager::Serialize() ERROR: {}", e.what());
		}
	}

	void EditorAssetManager::Deserialize()
	{
		mAssetRegistry.clear();
		mPathToHandle.clear();
		mSourcePathToHandle.clear();

		auto directory = GetDirectory();
		if (!std::filesystem::exists(directory))
			return;

		for (auto &entry : std::filesystem::recursive_directory_iterator(directory))
		{
			const auto &path = entry.path();
			const auto &ext = path.extension();

			if (ext != ".meta")
				continue;

			FAssetMetaData metaData{};

			try
			{
				std::ifstream in(path, std::ios::in);
				cereal::JSONInputArchive ar(in);
				ar(MAKE_NVP("MetaData", metaData));

				if (!metaData.SourcePath.empty())
				{
					auto sourcePath = metaData.SourcePath.is_absolute() ? metaData.SourcePath : GetDirectory() / metaData.SourcePath;
					sourcePath = NormalizePath(sourcePath);
					if (!std::filesystem::exists(sourcePath))
					{
						LOG_WARN("EditorAssetManager::Deserialize() Source file {} does not exist for asset {}", sourcePath.string(), metaData.Handle.ToString());
						continue;
					}

					metaData.SourcePath = sourcePath;
				}

				mAssetRegistry.emplace(metaData.Handle, metaData);
				if (!metaData.SourcePath.empty())
					mSourcePathToHandle.emplace(metaData.SourcePath, metaData.Handle);

				auto assetPath = path;
				assetPath.replace_extension(".asset");
				if (!std::filesystem::exists(assetPath) && !metaData.SourcePath.empty() && std::filesystem::path(metaData.Name).parent_path().empty())
					assetPath = GetDirectory() / metaData.Name / (metaData.Name + ".asset");

				mPathToHandle.emplace(NormalizeAssetPath(assetPath, GetDirectory()), metaData.Handle);
			}
			catch (std::exception &e)
			{
				LOG_ERROR("EditorAssetManager::Deserialize() ERROR: File: {} -  {}", path.string(), e.what());
			}
		}

		for (auto &[handle, metaData] : mAssetRegistry)
		{
			if (IsAssetOutofDate(metaData))
			{
				ReimportAsset(handle);
			}
		}
	}

	bool EditorAssetManager::IsAssetOutofDate(const FAssetMetaData &metaData) const
	{
		if (!std::filesystem::exists(metaData.SourcePath))
		{
			return false;
		}

		auto timestamp = std::filesystem::last_write_time(metaData.SourcePath).time_since_epoch().count();
		return timestamp > metaData.SourceTimeStamp;
	}

	std::filesystem::path EditorAssetManager::GetDirectory() const
	{
		return !mDirectory.empty() ? mDirectory : std::filesystem::current_path();
	}

	std::filesystem::path EditorAssetManager::GetAssetPath(const std::string &name) const
	{
		return GetDirectory() / (name + ".asset");
	}

	std::filesystem::path EditorAssetManager::GetAssetPath(const FAssetMetaData &metaData) const
	{
		auto name = std::filesystem::path(metaData.Name);
		if (!metaData.SourcePath.empty() && name.parent_path().empty())
		{
			auto nestedPath = GetDirectory() / name / (name.filename().string() + ".asset");
			if (std::filesystem::exists(nestedPath))
				return nestedPath;
		}

		return GetAssetPath(metaData.Name);
	}

	std::filesystem::path BHive::EditorAssetManager::GetMetaDataPath(const FAssetMetaData &metaData) const
	{
		auto path = GetAssetPath(metaData);
		path.replace_extension(".meta");
		return path;
	}

} // namespace BHive
