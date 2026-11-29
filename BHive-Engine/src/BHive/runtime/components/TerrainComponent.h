#pragma once

#include "ColliderComponent.h"
#include "asset/AssetHandle.h"
#include "runtime/Terrain.h"
#include "gfx/renderers/RenderData.h"
#include "gfx/mesh/StaticMesh.h"
#include "runtime/navigation/INavSource.h"

namespace BHive
{
	class Material;
	class SkyMaterial;

	struct BHIVE_API TerrainComponent : public ColliderComponent, public INavTerrainSource
	{
		TerrainComponent() = default;
		TerrainComponent(const TerrainComponent &) = default;

		AssetHandle<TerrainAsset> TerrainAsset;

		void Build();

		void SetMaterial(AssetHandle<Material> material);

		AssetHandle<Material> GetMaterial() { return mTerrainMaterial.Get(0); }

		void Begin() override;

		void End() override;

		void OnRender(const FComponentRenderContext &context) override;

		void Save(cereal::BinaryOutputArchive &ar) const override;

		void Load(cereal::BinaryInputArchive &ar) override;

		void Generate(NavigationGrid &grid) const override;

		void *GetGeometry() override;

		bool IsPhysicsVisualizationEnabled() const override { return false; }

		Terrain &GetTerrain() { return mTerrain; }

		REFLECTABLEV(ColliderComponent)

	private:
		Terrain mTerrain{nullptr};
		MaterialTable mTerrainMaterial{1};
		Ref<StaticMesh> mTerrainMesh;
		ContextHandle mRenderContext{};

		bool mDirtyFlags[2]{false, false};
	};

	REFLECT_EXTERN(TerrainComponent)

	class BHIVE_API SkyComponent : public Component
	{
	public:
		SkyComponent();
		SkyComponent(const SkyComponent &) = default;

		void OnRender(const FComponentRenderContext &context) override;

		Ref<SkyMaterial> GetMaterial() const { return mMaterial; }

		REFLECTABLEV(Component)

	private:
		Ref<SkyMaterial> mMaterial;
	};

	REFLECT_EXTERN(SkyComponent)
} // namespace BHive