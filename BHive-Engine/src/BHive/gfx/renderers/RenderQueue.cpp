#include "gfx/mesh/BaseMesh.h"
#include "Renderer.h"
#include "RenderQueue.h"

namespace BHive
{
	void FRenderQueue::Init(uint32_t maxObjects)
	{
		Contexts.reserve(maxObjects);
	}

	FMeshSubmissionContext &FRenderQueue::ResolveContext(ContextHandle h)
	{
		auto &ctx = Contexts.at(h.ContextIndex);

		if (!ctx.Active || ctx.Generation != h.Generation)
			throw std::runtime_error("Stale  or invalid context handle");

		return ctx;
	}

	int32_t FRenderQueue::AddSubmissionContext()
	{
		for (uint32_t i = 0; i < Contexts.size(); i++)
		{
			if (!Contexts[i].Active)
			{
				Contexts[i].Active = true;
				return i;
			}
		}

		Contexts.emplace_back();
		return Contexts.size() - 1;
	}

	void FRenderQueue::RemoveSubmissionsForContext(ContextHandle h)
	{
		const int32_t ctxIndex = h.ContextIndex;

		auto pred = [ctxIndex](const FSubMeshSubmission &s) { return s.Context.ContextIndex == ctxIndex; };

		Opaque.erase(std::remove_if(Opaque.begin(), Opaque.end(), pred), Opaque.end());
		Transparent.erase(std::remove_if(Transparent.begin(), Transparent.end(), pred), Transparent.end());
		ShadowPassRenderData.erase(std::remove_if(ShadowPassRenderData.begin(), ShadowPassRenderData.end(), pred), ShadowPassRenderData.end());
		RenderPassRenderData.erase(std::remove_if(RenderPassRenderData.begin(), RenderPassRenderData.end(), pred), RenderPassRenderData.end());

		auto &ctx = Contexts[ctxIndex];
		ctx.Active = false;
		ctx.Mesh.reset();
	}

	void FRenderQueue::AddSubmissionsForMesh(ContextHandle h, Ref<BaseMesh> mesh)
	{
		const int32_t ctxIndex = h.ContextIndex;
		if (ctxIndex < 0)
			return;

		auto &ctx = Contexts.at(ctxIndex);
		ctx.Active = true;
		ctx.Mesh = mesh;
		ctx.VAO = mesh->GetVertexArray();
		ctx.BaseVertex = mesh->GetBaseVertex();
		ctx.BaseIndex = mesh->GetBaseIndex();
		ctx.GeometryPage = mesh->GetGeometryPage();
		ctx.ShaderMeshType = mesh->IsSkeletal() ? EShaderMeshType::Skeletal : EShaderMeshType::Static;
		const auto &materials = ctx.Materials;
		const auto &subMeshes = mesh->GetSubMeshes();

		for (auto &s : subMeshes)
		{
			auto material = materials.Get(s.MaterialIndex);
			auto materialRef = material.Get();
			if (!materialRef)
			{
				if (material.GetID().IsValid())
				{
					const auto typeName = AssetManager::GetAssetType(material.GetID()).get_name().to_string();
					LOG_ERROR("Material handle {} (type '{}') failed to resolve for entity {} at index {}", material.GetID().ToString(), typeName, ctx.EntityID, s.MaterialIndex);
				}
				else
				{
					LOG_WARN("No material assigned at index {} for entity {}", s.MaterialIndex, ctx.EntityID);
				}
				continue;
			}

			FSubMeshSubmission sub{};
			sub.Context = {ctxIndex, ctx.Generation};
			sub.SubMesh = s;
			sub.Material = materialRef;
			sub.BitFlags[0] = materialRef->IsTransparent();
			sub.BitFlags[1] = materialRef->ShouldCastShadows();
			AddSubmission(sub);
		}
	}

	void FRenderQueue::UpdateMaterials(ContextHandle h, const MaterialTable &materials)
	{
		if (!IsHandleValid(h))
			return;

		auto &ctx = ResolveContext(h);
		ctx.Materials = materials;

		const int32_t ctxIndex = h.ContextIndex;
		auto pred = [ctxIndex](const FSubMeshSubmission &s) { return s.Context.ContextIndex == ctxIndex; };
		Opaque.erase(std::remove_if(Opaque.begin(), Opaque.end(), pred), Opaque.end());
		Transparent.erase(std::remove_if(Transparent.begin(), Transparent.end(), pred), Transparent.end());
		ShadowPassRenderData.erase(std::remove_if(ShadowPassRenderData.begin(), ShadowPassRenderData.end(), pred), ShadowPassRenderData.end());
		RenderPassRenderData.erase(std::remove_if(RenderPassRenderData.begin(), RenderPassRenderData.end(), pred), RenderPassRenderData.end());

		if (ctx.Mesh)
			AddSubmissionsForMesh(h, ctx.Mesh);

		OnQueueChanged.Broadcast();
	}

	ContextHandle FRenderQueue::AddMesh(const FMeshSubmissionRequest &request)
	{
		auto mesh = request.Mesh;
		if (!mesh)
			return {};

		auto ctxIndex = AddSubmissionContext();
		auto &ctx = Contexts.at(ctxIndex);
		ctx.Active = true;
		ctx.Transform = request.Transform;
		ctx.EntityID = request.EntityID;
		ctx.IsInstanced = request.IsInstanced;
		ctx.InstanceTransforms = request.InstanceTransforms;
		ctx.Mesh = mesh;
		ctx.VAO = mesh->GetVertexArray();
		ctx.BaseVertex = mesh->GetBaseVertex();
		ctx.BaseIndex = mesh->GetBaseIndex();
		ctx.GeometryPage = mesh->GetGeometryPage();
		ctx.ShaderMeshType = mesh->IsSkeletal() ? EShaderMeshType::Skeletal : EShaderMeshType::Static;
		ctx.Generation = ++mGenerationVersion;
		ctx.Materials = request.Materials;

		const auto &subMeshes = mesh->GetSubMeshes();
		for (auto &s : subMeshes)
		{
			auto material = request.Materials.Get(s.MaterialIndex);
			auto materialRef = material.Get();
			if (!materialRef)
			{
				if (material.IsValid())
				{
					const auto typeName = AssetManager::GetAssetType(material.GetID()).get_name().to_string();
					LOG_ERROR(
						"RenderQueue - Material handle {} (type '{}') failed to resolve for entity {} at index {}",
						material.GetID().ToString(),
						typeName,
						request.EntityID,
						s.MaterialIndex
					);
				}
				else
				{
					LOG_WARN("RenderQueue - No material assigned at index {} for entity {}", s.MaterialIndex, request.EntityID);
				}
				continue;
			}

			FSubMeshSubmission sub{};
			sub.Context = {ctxIndex, mGenerationVersion};
			sub.SubMesh = s;
			sub.BitFlags[0] = materialRef->IsTransparent();
			sub.BitFlags[1] = materialRef->ShouldCastShadows();
			sub.Material = materialRef;
			AddSubmission(sub);
		}

		return ContextHandle{ctxIndex, ctx.Generation};
	}

	void FRenderQueue::AddSubmission(FSubMeshSubmission &submission)
	{
		auto flags = submission.BitFlags;
		auto &submissions = flags[0] ? Transparent : Opaque;
		submissions.emplace_back(submission);

		if (flags[1])
			ShadowPassRenderData.emplace_back(submission);
	}

	void FRenderQueue::SortTransparent(const glm::mat4 &view)
	{
		// back-to-front
		static auto sorting = [=](FSubMeshSubmission &a, FSubMeshSubmission &b)
		{
			auto &aCtx = ResolveContext(a.Context);
			auto &bCtx = ResolveContext(b.Context);

			float za = (view * glm::vec4(aCtx.Transform.Translation, 1.0f)).z;
			float zb = (view * glm::vec4(bCtx.Transform.Translation, 1.0f)).z;
			return za > zb;
		};

		std::sort(Transparent.begin(), Transparent.end(), sorting);
	}

	void FRenderQueue::BuildQueue(const glm::mat4 &view)
	{
		SortTransparent(view);
	}

	void FRenderQueue::Reset()
	{
		Contexts.clear();
		Opaque.clear();
		Transparent.clear();
		ShadowPassRenderData.clear();
		RenderPassRenderData.clear();
		mGenerationVersion = 0;
	}

	bool FRenderQueue::IsHandleValid(ContextHandle handle) const
	{
		if (handle.ContextIndex >= Contexts.size())
			return false;

		const auto &ctx = Contexts.at(handle.ContextIndex);
		if (!ctx.Active)
			return false;

		if (ctx.Generation != handle.Generation)
			return false;

		return true;
	}
} // namespace BHive