#include "InstancedStaticMeshComponent.h"
#include "gfx/mesh/StaticMesh.h"
#include "gfx/renderers/SceneRenderer.h"
#include "runtime/GameObject.h"

namespace BHive
{
	void InstancedStaticMeshComponent::SetInstances(const std::vector<FTransform> &transforms)
	{
		mInstances = transforms;
		MarkDirty();
	}

	void InstancedStaticMeshComponent::SetInstance(uint32_t index, const FTransform &transform)
	{
		if (index < mInstances.size())
		{
			mInstances[index] = transform;
			MarkDirty();
		}
		else
		{
			LOG_WARN("InstancedStaticMeshComponent::SetInstance: Index {} is out of bounds (size: {})", index, mInstances.size());
		}
	}

	void InstancedStaticMeshComponent::OnRender(const FComponentRenderContext &context)
	{
		auto mesh = GetStaticMesh();
		if (!mesh && mRenderContext.ContextIndex != -1)
		{
			context.Scene.UpdateMesh(mRenderContext, nullptr);
			mRenderContext = {};
			mSubmittedMesh.reset();
			return;
		}

		if (!mesh)
			return;

		if (mRenderContext.ContextIndex == -1)
		{
			if (mInstances.empty())
				return;

			FMeshSubmissionRequest request{};
			request.Mesh = mesh.Get();
			request.Materials = GetMaterials();
			request.Transform = GetWorldTransform();
			request.EntityID = context.EntityID;
			request.IsInstanced = true;
			request.InstanceTransforms = GetInstances();
			context.Scene.SubmitMesh(request, mRenderContext);
			mSubmittedMesh = mesh.Get();
			return;
		}

		if (context.IsDirty)
		{
			if (mSubmittedMesh != mesh.Get())
			{
				context.Scene.UpdateMesh(mRenderContext, mesh.Get());
				mSubmittedMesh = mesh.Get();
			}

			context.Scene.UpdateTransform(mRenderContext, GetWorldTransform());
			context.Scene.UpdateInstanceTransforms(mRenderContext, GetInstances());
			context.Scene.UpdateMaterials(mRenderContext, GetMaterials());
		}
	}

	void InstancedStaticMeshComponent::Save(cereal::BinaryOutputArchive &ar) const
	{
		StaticMeshComponent::Save(ar);
		ar(mInstances);
	}

	void InstancedStaticMeshComponent::Load(cereal::BinaryInputArchive &ar)
	{
		StaticMeshComponent::Load(ar);
		ar(mInstances);
		MarkDirty();
	}

	REFLECT(InstancedStaticMeshComponent)
	{
		BEGIN_REFLECT(InstancedStaticMeshComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() COMPONENT_IMPL();
	}
} // namespace BHive