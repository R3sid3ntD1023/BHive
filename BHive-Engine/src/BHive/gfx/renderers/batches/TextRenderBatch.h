#pragma once

#include "gfx/material/Material.h"
#include "RenderBatch.h"
#include "TextureBatch.h"
#include "VertexBatchBuffer.h"

namespace BHive
{
	struct TextVertex
	{
		glm::vec4 Position;
		glm::vec2 TexCoord;
		glm::vec4 Color;
		int32_t Texture;
		glm::vec2 Thickness;
		glm::vec2 Outline;
		glm::vec4 OutlineColor;
		int32_t EntityID{-1};

		static BufferLayout GetLayout()
		{
			return {
				{EShaderDataType::Float4},
				{EShaderDataType::Float2},
				{EShaderDataType::Float4},
				{EShaderDataType::Int},
				{EShaderDataType::Float2},
				{EShaderDataType::Float2},
				{EShaderDataType::Float4},
				{EShaderDataType::Int}
			};
		}
	};

	struct BHIVE_API TextRenderBatch : public IRenderBatch
	{
		static const uint32_t sMaxQuads = 20'000;
		static const uint32_t sMaxVertexCount = sMaxQuads * 4;
		static const uint32_t sMaxIndexCount = sMaxQuads * 6;

		void Initialize() override;

		bool NeedsFlush(uint32_t vNeeded, uint32_t iNeeded) override;

		void StartBatch() override;

		void Flush(FPass &pass) override;

		void SetTextureBatch(TextureBatchData *texture_batch);

		bool IsActive() const override { return mIsActive; }

		void GrowBatch() override { mBuffer->GrowBuffer(); }

		VertexBatchBuffer<TextVertex> &GetBuffer() { return *mBuffer; }

	private:
		bool IsFull(uint32_t vNeeded, uint32_t iNeeded);

	private:
		TextureBatchData *mTextureBatch = nullptr;
		Scope<VertexBatchBuffer<TextVertex>> mBuffer;
		Material mMaterial;
		PipelinePtr mPipeline;
		bool mIsActive = false;
	};
} // namespace BHive