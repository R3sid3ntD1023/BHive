#include "TerrainComponent.h"
#include "gfx/renderers/SceneRenderer.h"
#include "runtime/GameObject.h"
#include "gfx/material/TerrainMaterial.h"
#include <physx/PxPhysicsAPI.h>

namespace BHive
{

	void TerrainComponent::Build()
	{
		if (!TerrainAsset)
			return;

		mTerrain = Terrain(TerrainAsset.Get());
		mTerrainMesh = CreateRef<StaticMesh>(mTerrain.BuildMesh());

		auto size = TerrainAsset->Parameters.WorldHalfSize;
		Offset = glm::vec3(-size, 0.0f, -size);

		mDirtyFlags[0] = true;
		MarkDirty();
	}

	void TerrainComponent::SetMaterial(AssetHandle<Material> material)
	{
		mTerrainMaterial.Set(0, material);
		mDirtyFlags[1] = true;
		MarkDirty();
	}

	void TerrainComponent::Begin()
	{
		if (TerrainAsset)
		{
			const float size = TerrainAsset->Parameters.WorldHalfSize;
			Offset = {-size, 0.0f, -size};
		}

		ColliderComponent::Begin();
		GetOwner()->GetWorld()->GetNavigationSystem().Register(this);
	}

	void TerrainComponent::End()
	{
		ColliderComponent::End();
		GetOwner()->GetWorld()->GetNavigationSystem().UnRegister(this);
	}

	void TerrainComponent::OnRender(const FComponentRenderContext &context)
	{
		if (!mTerrainMesh)
			return;

		if (context.IsDirty)
		{
			if (mRenderContext)
			{
				if (mDirtyFlags[0])
				{
					context.Scene.UpdateMesh(mRenderContext, mTerrainMesh);
					mDirtyFlags[0] = false;
				}

				if (mDirtyFlags[1])
				{
					context.Scene.UpdateMaterials(mRenderContext, mTerrainMaterial);
					mDirtyFlags[1] = false;
				}

				context.Scene.UpdateTransform(mRenderContext, GetWorldTransform());
			}
			else
			{
				FMeshSubmissionRequest request{};
				request.Mesh = mTerrainMesh;
				request.Materials = mTerrainMaterial;
				request.Transform = GetWorldTransform();
				request.EntityID = context.EntityID;
				context.Scene.SubmitMesh(request, mRenderContext);
			}
		}
	}

	void TerrainComponent::Save(cereal::BinaryOutputArchive &ar) const
	{
		ColliderComponent::Save(ar);
		ar(TerrainAsset, mTerrainMaterial);
	}

	void TerrainComponent::Load(cereal::BinaryInputArchive &ar)
	{
		ColliderComponent::Load(ar);
		ar(TerrainAsset, mTerrainMaterial);
	}

	void TerrainComponent::Generate(NavigationGrid &grid) const
	{
		for (int y = 0; y < grid.Height; ++y)
		{
			for (int x = 0; x < grid.Width; ++x)
			{
				auto &cell = grid.GetCell(x, y);

				glm::vec3 p = grid.GridToWorld(x, y);

				cell.Height = mTerrain.Height(p.x, p.z);
				cell.Slope = mTerrain.Slope(p.x, p.z);
				cell.Walkable = mTerrain.IsWalkable(p.x, p.z);

				p.y = cell.Height;
				cell.Position = p;
			}
		}
	}

	void *TerrainComponent::GetGeometry()
	{
		using namespace physx;

		if (!TerrainAsset)
			return nullptr;

		auto numRows = TerrainAsset->HeightResolution.y;
		auto numCols = TerrainAsset->HeightResolution.x;

		auto size = TerrainAsset->Parameters.WorldHalfSize;
		auto scale = TerrainAsset->Parameters.Scale;
		const auto &heights = TerrainAsset->Heights;
		constexpr PxI32 maxHeightSample = 255;

		std::vector<PxHeightFieldSample> samples(numRows * numCols);
		for (uint32_t z = 0; z < numRows; ++z)
		{
			for (uint32_t x = 0; x < numCols; ++x)
			{
				const uint32_t row = x;
				const uint32_t column = z;
				auto &sample = samples[row * numRows + column];
				sample.height = static_cast<PxI16>(2 * static_cast<PxI32>(heights[z * numCols + x]) - maxHeightSample);
				sample.materialIndex0 = 0;
				sample.materialIndex1 = 0;
			}
		}

		PxHeightFieldDesc hfDesc;
		hfDesc.format = PxHeightFieldFormat::eS16_TM;
		hfDesc.nbColumns = numRows;
		hfDesc.nbRows = numCols;
		hfDesc.samples.data = samples.data();
		hfDesc.flags = PxHeightFieldFlag::eNO_BOUNDARY_EDGES;
		hfDesc.samples.stride = sizeof(PxHeightFieldSample);

		PxHeightField *hf = PxCreateHeightField(hfDesc);

		auto heightScale = scale / float(maxHeightSample);
		auto rowScale = (size * 2.f) / float(numCols - 1);
		auto colScale = (size * 2.f) / float(numRows - 1);
		return new physx::PxHeightFieldGeometry(hf, PxMeshGeometryFlags(), heightScale, rowScale, colScale);
	}

	REFLECT(TerrainComponent)
	{
		BEGIN_REFLECT(TerrainComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY("Material", GetMaterial, SetMaterial)
			REFLECT_PROPERTY(TerrainAsset) COMPONENT_IMPL();
	}

	SkyComponent::SkyComponent()
	{
		mMaterial = CreateRef<SkyMaterial>();
	}

	void SkyComponent::OnRender(const FComponentRenderContext &context)
	{
		context.Scene.SubmitSky(mMaterial);
	}

	REFLECT(SkyComponent)
	{
		BEGIN_REFLECT(SkyComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() COMPONENT_IMPL();
	}

} // namespace BHive