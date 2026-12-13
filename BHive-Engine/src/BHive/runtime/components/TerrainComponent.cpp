#include "TerrainComponent.h"
#include "gfx/renderers/SceneRenderer.h"
#include "runtime/GameObject.h"
#include "gfx/material/TerrainMaterial.h"
#include "runtime/World.h"
#include <physx/PxPhysicsAPI.h>

namespace BHive
{

	void TerrainComponent::Build()
	{
		if (!mTerrainAsset)
			return;

		mTerrain = Terrain(mTerrainAsset.Get());
		mTerrainMesh = CreateRef<StaticMesh>(mTerrain.BuildMesh());

		auto size = mTerrainAsset->Parameters.WorldHalfSize;
		Offset = glm::vec3(-size, 0.0f, -size);

		mDirtyFlags[0] = true;
		MarkDirty();
	}

	void TerrainComponent::SetTerrainAsset(AssetHandle<TerrainAsset> asset)
	{
		mTerrainAsset = asset;
		Build();
	}

	void TerrainComponent::SetMaterial(AssetHandle<Material> material)
	{
		mTerrainMaterial.Set(0, material);
		mDirtyFlags[1] = true;
		MarkDirty();
	}

	void TerrainComponent::Begin()
	{
		if (mTerrainAsset)
		{
			const float size = mTerrainAsset->Parameters.WorldHalfSize;
			Offset = {-size, 0.0f, -size};
		}

		if (!mTerrainMesh)
			Build();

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

				for (auto foilage : mTerrainAsset->Foilage)
				{
					FMeshSubmissionRequest request{};
					request.Mesh = foilage.Mesh.Get();
					request.Materials = foilage.Materials;
					request.Transform = GetWorldTransform();
					request.InstanceTransforms = foilage.Placements;
					request.IsInstanced = true;
					request.EntityID = context.EntityID;
					context.Scene.SubmitMesh(request, mRenderContext);
				}
			}
		}
	}

	template <typename Ar>
	void TerrainComponent::Serialize(Ar &ar)
	{
		ColliderComponent::Serialize(ar);
		ar(MAKE_NVP("Terrain", mTerrainAsset), MAKE_NVP("Material", mTerrainMaterial));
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
				cell.Walkable = mTerrain.IsSlopeWalkable(cell.Slope);

				p.y = cell.Height;
				cell.Position = p;
			}
		}
	}

	void *TerrainComponent::GetGeometry()
	{
		using namespace physx;

		if (!mTerrainAsset)
			return nullptr;

		auto numRows = mTerrainAsset->HeightResolution.y;
		auto numCols = mTerrainAsset->HeightResolution.x;

		auto size = mTerrainAsset->Parameters.WorldHalfSize;
		auto scale = mTerrainAsset->Parameters.Scale;
		const auto &heights = mTerrainAsset->Heights;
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
			REFLECT_PROPERTY(mTerrainAsset) COMPONENT_IMPL();
	}

	SkyComponent::SkyComponent()
	{
		mMaterial = CreateRef<SkyMaterial>();
	}

	void SkyComponent::OnRender(const FComponentRenderContext &context)
	{
		context.Scene.SubmitSky(mMaterial);
	}

	template <typename Ar>
	void SkyComponent::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(Procudural), MAKE_NVP(SunDirection), MAKE_NVP(Overcast), MAKE_NVP(Dark), MAKE_NVP(Flash));
		if (Ar::is_loading::value)
		{
			FSkyBakeParameters params{SunDirection, Overcast, Dark, Flash};
			mMaterial->SetBakeParameters(params);
			mMaterial->SetProcedural(Procudural);
			mMaterial->RequestBake();
		}
	}

	REFLECT(SkyComponent)
	{
		BEGIN_REFLECT(SkyComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() COMPONENT_IMPL();
	}

} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::TerrainComponent)
REGISTER_COMPONENT_SERIALIZER(BHive::SkyComponent)