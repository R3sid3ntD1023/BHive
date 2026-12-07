#include "BaseMesh.h"
#include "MeshManager.h"
#include "glad/glad.h"

namespace BHive
{
	BaseMesh::BaseMesh(const FMeshData &data)
		: mData(data)
	{
		Initialize();
	}

	void BaseMesh::Initialize()
	{

		CreateVertexArrayBuffer();
	}

	template <typename Ar>
	void BaseMesh::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(MAKE_NVP(mData));
		if constexpr (Ar::is_loading::value)
			Initialize();
	}

	void BaseMesh::CreateVertexArrayBuffer()
	{
		auto geometry = MeshManager::Get().Register(mData);
		mVertexArray = geometry.VertexArray;
		mGeometryPage = geometry.Page;
		mBaseVertex = geometry.BaseVertex;
		mBaseIndex = geometry.BaseIndex;
	}

	REFLECT(BaseMesh)
	{
		BEGIN_REFLECT(BaseMesh);
	}

	void MeshUtils::CalculateTangentsAndBitTangents(FVertex *vertices, size_t size)
	{
		for (size_t i = 0; i < size; i++)
		{
			auto &vertex = vertices[i];

			auto up = glm::vec3(0, 1, 0);
			auto normal = vertices[i].Normal;

			auto tangent = glm::cross(normal, up);
			auto bitangent = glm::cross(tangent, normal);
			tangent = glm::cross(normal, bitangent);

			vertex.BiNormal = bitangent;
			vertex.Tangent = tangent;
		}
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::BaseMesh)