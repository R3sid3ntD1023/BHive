#pragma once

namespace BHive
{
	struct FPass;

	struct IRenderBatch
	{
		virtual ~IRenderBatch() = default;

		virtual void Initialize() = 0;

		virtual void StartBatch() = 0;

		virtual void Flush(FPass &pass) = 0;

		virtual bool NeedsFlush(uint32_t vNeeded, uint32_t iNeeded) = 0;

		virtual bool IsActive() const = 0;

		virtual void GrowBatch() = 0;
	};
} // namespace BHive