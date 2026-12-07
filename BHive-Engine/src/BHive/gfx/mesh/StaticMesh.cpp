#include "gfx/VertexArray.h"
#include "StaticMesh.h"

namespace BHive
{
	StaticMesh::StaticMesh(const FMeshData &data)
		: BaseMesh(data)
	{
	}

	template <typename Ar>
	void StaticMesh::Serialize(Ar &ar)
	{
		BaseMesh::Serialize(ar);
	}

	REFLECT(StaticMesh)
	{
		BEGIN_REFLECT(StaticMesh)
		REFLECT_CONSTRUCTOR();
		rttr::type::register_wrapper_converter_for_base_classes<Ref<StaticMesh>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::StaticMesh)