#include "gfx/rendergraph/Commands.h"
#include "gfx/VertexArray.h"
#include "RenderBatch.h"

namespace BHive
{
	RenderBatch::RenderBatch(Ref<FRenderQueue> queue, uint32_t maxObjects)
		: mQueue(queue)
	{
		ObjectDatas.reserve(maxObjects);
		DrawCommands.reserve(maxObjects);
	}

	void RenderBatch::Build(const SubMeshSubmissions &bucket)
	{
		MaterialBatches.clear();
		ObjectDatas.clear();
		DrawCommands.clear();

		for (auto &o : bucket)
		{
			auto &ctx = mQueue->ResolveContext(o.Context);
			auto &batch = MaterialBatches[ctx.VAO][o.Material][ctx.ShaderMeshType];
			batch.Submissions.push_back(&o);
		}

		for (auto &[vao, materials] : MaterialBatches)
		{
			for (auto &[material, variants] : materials)
			{
				for (auto &[meshType, batch] : variants)
				{
					batch.FirstCommand = static_cast<uint32_t>(DrawCommands.size());
					for (const auto *submission : batch.Submissions)
					{
						auto &ctx = mQueue->ResolveContext(submission->Context);
						const auto &submesh = submission->SubMesh;
						auto &command = DrawCommands.emplace_back();
						command.indexCount = submesh.IndexCount;
						command.instanceCount = 0;
						command.firstIndex = ctx.BaseIndex + submesh.StartIndex;
						command.vertexOffset = static_cast<int32_t>(ctx.BaseVertex + submesh.StartVertex);
						command.firstInstance = static_cast<uint32_t>(ObjectDatas.size());

						const auto drawCommandIndex = static_cast<uint32_t>(DrawCommands.size() - 1);
						auto appendInstance = [&](const FTransform &transform)
						{
							glm::vec3 worldCenter = transform.TransformPoint(submesh.Bounds.GetCenter());
							float radius = submesh.Bounds.GetRadius() * glm::compMax(transform.Scale);

							auto &instance = ObjectDatas.emplace_back();
							instance.CenterRadius = glm::vec4(worldCenter, radius);
							instance.ModelMatrix = transform.ToMat4();
							instance.DrawCommandIndex = drawCommandIndex;
							instance.BoneOffset = ctx.BoneOffset;
						};

						if (ctx.IsInstanced)
						{
							for (const auto &instanceTransform : ctx.InstanceTransforms)
								appendInstance(ctx.Transform * instanceTransform * submesh.Transformation);
						}
						else
						{
							appendInstance(ctx.Transform * submesh.Transformation);
						}
					}
					batch.CommandCount = static_cast<uint32_t>(DrawCommands.size()) - batch.FirstCommand;
				}
			}
		}
	}

	void RenderBatch::Draw(FPass &pass, BufferPtr indirect)
	{
		// render meshes
		for (auto &[vao, matMap] : MaterialBatches)
		{
			auto v = vao.As<VertexArray>();
			v->DeclareAccess(pass);
			pass.Emplace<CmdBindVertexArray>()(vao);

			for (auto &[material, variants] : matMap)
			{
				if (!material)
					continue;

				for (auto &[meshType, batch] : variants)
				{
					if (batch.CommandCount == 0)
						continue;

					pass.Emplace<CmdBindMaterial>()(material.get(), meshType);
					uint32_t offset = batch.FirstCommand * sizeof(MultiDrawIndirectCommand);
					pass.UseBuffer(indirect, EBufferUsage::IndirectRead);
					pass.Emplace<CmdMultiDrawIndexedIndirect>()(ETopologyMode::Triangles, indirect, batch.CommandCount, sizeof(MultiDrawIndirectCommand), offset);
				}
			}
		}
	}
} // namespace BHive