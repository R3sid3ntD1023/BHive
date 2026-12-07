#pragma once

#include "BaseMesh.h"
#include "core/Core.h"

namespace BHive
{
	class BHIVE_API StaticMesh : public BaseMesh
	{
	public:
		StaticMesh() = default;
		StaticMesh(const FMeshData &data);

		template <typename Ar>
		void Serialize(Ar &ar);

		REFLECTABLEV(BaseMesh)
	};

	REFLECT_EXTERN(StaticMesh)
} // namespace BHive