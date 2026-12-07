#include "AssetSerializer.h"

namespace BHive
{
	Ref<Asset> AssetSerializer::Import(const std::filesystem::path &path, const rttr::type &type)
	{

		if (!type)
		{
			LOG_ERROR("AssetSerializer::Import() failed to read type for {}", path);
			return nullptr;
		}

		if (!type.get_constructor())
		{
			LOG_ERROR("AssetSerializer::Import() no default constructor found for type {} for {}", type, path);
			return nullptr;
		}

		auto var = type.create();
		if (!var.is_valid())
		{
			LOG_ERROR("AssetSerializer::Import() failed to create instance of type {}", type);
			return nullptr;
		}

		try
		{
			std::ifstream in(path, std::ios::binary | std::ios::in);

			cereal::BinaryInputArchive ar(in);

			auto asset = var.get_value<Ref<Asset>>();
			asset->Serialize(ar);

			LOG_TRACE("AssetSerializer::Import() Imported asset from {}", path);

			return asset;
		}
		catch (const std::exception &e)
		{
			LOG_ERROR("AssetSerializer::Import() Exception {} - {}", path, e.what());
		}

		return nullptr;
	}

	bool AssetSerializer::Export(const Ref<Asset> &asset, const std::filesystem::path &path)
	{
		if (!asset)
			return false;

		try
		{
			auto parent_directory = path.parent_path();
			if (!std::filesystem::exists(parent_directory))
			{
				std::filesystem::create_directory(parent_directory);
			}

			std::ofstream out(path, std::ios::out | std::ios::binary);
			cereal::BinaryOutputArchive ar(out);
			asset->Serialize(ar);

			LOG_TRACE("AssetSerializer::Export() Exported asset to {}", path);
			return true;
		}
		catch (const std::exception &e)
		{
			LOG_ERROR("AssetSerializer::Export() Exception: {} - {}", path, e.what());
		}

		return false;
	}

	bool AssetSerializer::ConvertToBinary(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset)
	{
		try
		{
			ConvertTo<cereal::JSONInputArchive, cereal::BinaryOutputArchive>(inputPath, outputPath, asset);
		}
		catch (const std::exception &e)
		{
			LOG_ERROR("AssetSerializer::ConvertToBinary() Exception {} - {}", inputPath.filename().string(), e.what());
			return false;
		}

		return true;
	}

	bool AssetSerializer::ConvertToJSON(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset)
	{
		try
		{
			ConvertTo<cereal::BinaryInputArchive, cereal::JSONOutputArchive>(inputPath, outputPath, asset);
		}
		catch (const std::exception &e)
		{
			LOG_ERROR("AssetSerializer::ConvertToBinary() Exception {} - {}", inputPath.filename().string(), e.what());
			return false;
		}

		return true;
	}

} // namespace BHive