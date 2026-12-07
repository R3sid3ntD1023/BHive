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
		}
		else
		{
			mInstances.resize(index + 1);
			mInstances[index] = transform;
		}

		MarkDirty();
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

	template <typename Ar>
	void InstancedStaticMeshComponent::Serialize(Ar &ar)
	{
		StaticMeshComponent::Serialize(ar);
		ar(MAKE_NVP(mInstances));
		if constexpr (Ar::is_loading::value)
			MarkDirty();
	}

	REFLECT(InstancedStaticMeshComponent)
	{
		BEGIN_REFLECT(InstancedStaticMeshComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::InstancedStaticMeshComponent)