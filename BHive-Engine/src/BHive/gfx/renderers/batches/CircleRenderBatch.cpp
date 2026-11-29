#include "CircleRenderBatch.h"
#include "gfx/ShaderManager.h"
#include "gfx/renderers/Renderer.h"

namespace BHive
{
#define CIRCLE_PIPELINE_NAME "CirclePipeline"

	void CircleRenderBatch::Initialize()
	{
		mBuffer = CreateScope<VertexBatchBuffer<CircleVertex>>(sMaxVertexCount, sMaxIndexCount, true);

		auto state = Pipeline::GetDefaultGraphicsPipelineState();
		state.Raster.CullEnabled = false;
		state.Depth.DepthWrite = false;

		mCircleMaterial = Material("Circle.glsl");
		mPipeline = PipelineFactory::Create(state);
	}

	void CircleRenderBatch::StartBatch()
	{
		mBuffer->Reset();

		mIsActive = true;
	}

	bool CircleRenderBatch::NeedsFlush(uint32_t vNeeded, uint32_t iNeeded)
	{
		return IsFull(vNeeded, iNeeded);
	}

	void CircleRenderBatch::Flush(FPass &pass)
	{
		if (mBuffer->GetIndexCount() == 0)
			return;

		mBuffer->Upload();

		pass.Emplace<CmdBindPipeline>()(mPipeline);
		pass.Emplace<CmdBindMaterial>()(&mCircleMaterial);
		pass.Emplace<CmdDrawIndexed>()(ETopologyMode::Triangles, mBuffer->GetVAO(), mBuffer->GetIndexCount());

		mIsActive = false;
	}

	bool CircleRenderBatch::IsFull(uint32_t vNeeded, uint32_t iNeeded)
	{
		auto [vcp, icp] = mBuffer->GetCapaity();
		return (mBuffer->GetVertexCount() + vNeeded > vcp) || (mBuffer->GetIndexCount() + iNeeded > icp);
	}
} // namespace BHive