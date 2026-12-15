#pragma once

#include "ColliderComponent.h"
#include "asset/AssetHandle.h"
#include "runtime/Terrain.h"
#include "gfx/renderers/RenderData.h"
#include "gfx/mesh/StaticMesh.h"
#include "ai/INavSource.h"

namespace BHive
{
	class Material;
	class SkyMaterial;

	struct BHIVE_API TerrainComponent : public ColliderComponent, public INavTerrainSource
	{

		TerrainComponent() = default;
		TerrainComponent(const TerrainComponent &) = default;

		void SetTerrainAsset(AssetHandle<TerrainAsset> asset);

		void SetMaterial(AssetHandle<Material> material);

		AssetHandle<Material> GetMaterial() { return mTerrainMaterial.Get(0); }

		void Begin() override;

		void End() override;

		void OnRender(const FComponentRenderContext &context) override;

		template <typename Ar>
		void Serialize(Ar &ar);

		void Generate(NavigationGrid &grid) const override;

		void *GetGeometry() override;

		bool IsPhysicsVisualizationEnabled() const override { return false; }

		Terrain &GetTerrain() { return mTerrain; }

		REFLECTABLEV(ColliderComponent)

	private:
		void Build();

	private:
		Terrain mTerrain{nullptr};
		MaterialTable mTerrainMaterial{1};
		Ref<StaticMesh> mTerrainMesh;
		AssetHandle<TerrainAsset> mTerrainAsset;
		ContextHandle mRenderContext{};
		std::vector<ContextHandle> mFoilageContexts;

		bool mDirtyFlags[2]{false, false};
	};

	REFLECT_EXTERN(TerrainComponent)

	class BHIVE_API SkyComponent : public Component
	{
	public:
		SkyComponent();
		SkyComponent(const SkyComponent &) = default;

		bool Procudural = false;
		glm::vec3 SunDirection{1, -.5, 0};
		float Overcast = .2;
		float Dark = 0;
		float Flash = 0;

		void OnRender(const FComponentRenderContext &context) override;

		template <typename Ar>
		void Serialize(Ar &ar);

		Ref<SkyMaterial> GetMaterial() const { return mMaterial; }

		REFLECTABLEV(Component)

	private:
		Ref<SkyMaterial> mMaterial;
		};

	REFLECT_EXTERN(SkyComponent)
} // namespace BHive