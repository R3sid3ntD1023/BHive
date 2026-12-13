#pragma once

#include "asset/Factory.h"
#include "importers/MeshImportResolver.h"

namespace BHive
{
	class MeshFactory : public Factory
	{
	public:
		Ref<Asset> Import(const std::filesystem::path &path) override;

		rttr::type GetAssetType() const override;

		uint8_t GetCategory() const override { return 3; }

		std::string GetDisplayName() const override { return "Audio"; }

		std::vector<Ref<Asset>> GetOtherCreatedAssets() override { return mImportedAssets; }

	private:
		std::vector<Ref<Asset>> mImportedAssets;
	};
} // namespace BHive