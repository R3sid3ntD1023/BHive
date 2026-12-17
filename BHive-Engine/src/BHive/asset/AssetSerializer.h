#pragma once

#include "Asset.h"
#include "core/Core.h"

namespace BHive
{
	class BHIVE_API AssetSerializer
	{
	public:
		static Ref<Asset> Import(const std::filesystem::path &path, const rttr::type &type = InvalidType);

		static bool Export(const Ref<Asset> &asset, const std::filesystem::path &path);

		static constexpr const char *GetFileFilters() { return "BHive Asset (*.asset)\0*.asset\0"; }

		static bool ConvertToBinary(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset);

		static bool ConvertToJSON(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset);

	private:
		template <typename From, typename To>
		static bool ConvertTo(std::ifstream &in, std::ofstream &out, Asset *asset)
		{
			if (!asset || in.fail() || out.fail())
			{
				return false;
			}

			try
			{
				{

					From ar(in);
					ar(*asset);
				}

				To ar(out);
				ar(*asset);

				LOG_INFO("Converted Successfully!");
			}
			catch (const std::exception &e)
			{
				LOG_ERROR("Exception : AssetSerializer::ConvertTo() - {}", e.what());
				return false;
			}

			return true;
		}
	};
} // namespace BHive
