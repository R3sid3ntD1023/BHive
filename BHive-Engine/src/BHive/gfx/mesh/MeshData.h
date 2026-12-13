#pragma once

#include "core/Core.h"
#include "core/math/Transform.h"
#include "core/math/boundingbox/AABB.h"
#include "core/serialization/Serialization.h"
#include "gfx/BufferLayout.h"

#define MAX_BONE_INFLUENCE 4

namespace BHive
{
	struct FVertex
	{
		glm::vec3 Position{0.f, 0.f, 0.0f};
		glm::vec2 TexCoord{0.f, 0.f};
		glm::vec3 Normal{0.f, 0.f, 1.f};
		glm::vec3 Tangent{0.f, 0.f, 0.f};
		glm::vec3 BiNormal{0.f, 0.0f, .0f};
		glm::vec4 Color{0.f, 0.0f, 0.f, 0.f};
		glm::ivec4 BoneIDs = {-1, -1, -1, -1};
		glm::vec4 Weights = {0.f, 0.f, 0.f, 0.f};

		static BufferLayout Layout()
		{
			return {
				{EShaderDataType::Float3},
				{EShaderDataType::Float2},
				{EShaderDataType::Float3},
				{EShaderDataType::Float3},
				{EShaderDataType::Float3},
				{EShaderDataType::Float4},
				{EShaderDataType::Int4},
				{EShaderDataType::Float4}
			};
		}

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP(Position), MAKE_NVP(TexCoord), MAKE_NVP(Normal), MAKE_NVP(Tangent), MAKE_NVP(BiNormal), MAKE_NVP(Color), MAKE_NVP(BoneIDs), MAKE_NVP(Weights));
		}
	};

	struct FSubMesh
	{
		uint32_t StartVertex = 0;
		uint32_t StartIndex = 0;
		uint32_t IndexCount = 0;
		int32_t MaterialIndex = 0;
		FTransform Transformation;
		AABB Bounds;

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP(StartIndex), MAKE_NVP(StartVertex), MAKE_NVP(IndexCount), MAKE_NVP(Transformation), MAKE_NVP(MaterialIndex), MAKE_NVP(Bounds));
		}
	};

	struct FMeshData
	{
		std::vector<FSubMesh> SubMeshes;
		std::vector<FVertex> Vertices;
		std::vector<uint32_t> Indices;
		uint32_t MaterialCount;
		AABB Bounds;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(SubMeshes), MAKE_NVP(Vertices), MAKE_NVP(Indices), MAKE_NVP(MaterialCount), MAKE_NVP(Bounds));
		}
	};
} // namespace BHive