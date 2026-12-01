#pragma once

#include "StaticMeshComponent.h"

namespace BHive
{
	struct BHIVE_API InstancedStaticMeshComponent : public StaticMeshComponent
	{

		void SetInstances(const std::vector<FTransform> &transforms);

		void SetInstance(uint32_t index, const FTransform &transform);

		void OnRender(const FComponentRenderContext &context) override;

		int32_t GetCount() { return (uint32_t)mInstances.size(); }

		const std::vector<FTransform> &GetInstances() const { return mInstances; }

		void Save(cereal::BinaryOutputArchive &ar) const override;

		void Load(cereal::BinaryInputArchive &ar) override;

		REFLECTABLEV(StaticMeshComponent)

	protected:
		std::vector<FTransform> mInstances;
		ContextHandle mRenderContext{};
		Ref<StaticMesh> mSubmittedMesh;
	};

	REFLECT_EXTERN(InstancedStaticMeshComponent)
} // namespace BHive