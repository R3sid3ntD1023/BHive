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

		static bool ConvertToBinary(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset);

		static bool ConvertToJSON(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset);

	private:
		template <typename From, typename To>
		static void ConvertTo(const std::filesystem::path &inputPath, const std::filesystem::path &outputPath, Asset *asset)
		{
			{
				std::ifstream in(inputPath, std::ios::in);
				From ar(in);
				asset->Serialize(ar);
			}

			std::ofstream out(outputPath, std::ios::out | std::ios::binary);
			To ar(out);
			asset->Serialize(ar);
		}
	};
} // namespace BHive