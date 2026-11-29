#include "gfx/animation/Skeleton.h"
#include "gfx/mesh/SkeletalMesh.h"
#include "gfx/mesh/StaticMesh.h"
#include "MeshFactory.h"

namespace BHive
{
	Ref<StaticMesh> MeshFactory::CreateStatic(const FMeshData &meshData)
	{
		return CreateRef<StaticMesh>(meshData);
	}

	Ref<SkeletalMesh> MeshFactory::CreateSkeletal(const FMeshData &meshData, SkeletonPtr skeleton)
	{
		return CreateRef<SkeletalMesh>(meshData, skeleton.As<Skeleton>());
	}

	Ref<StaticMesh> MeshFactory::CreateCube(float size)
	{
		const float s = size * .5f;
		std::vector<FVertex> vertices = {
			// front
			{.Position = {-s, -s, s}, .TexCoord = {0, 0}, .Normal = {0, 0, 1}, .Color = {1, 0, 0, 1}},
			{.Position = {s, -s, s}, .TexCoord = {1, 0}, .Normal = {0, 0, 1}, .Color = {1, 0, 0, 1}},
			{.Position = {s, s, s}, .TexCoord = {1, 1}, .Normal = {0, 0, 1}, .Color = {1, 0, 0, 1}},
			{.Position = {-s, s, s}, .TexCoord = {0, 1}, .Normal = {0, 0, 1}, .Color = {1, 0, 0, 1}},

			// back
			{.Position = {-s, s, -s}, .TexCoord = {0, 0}, .Normal = {0, 0, -1}, .Color = {1, 1, 0, 1}},
			{.Position = {s, s, -s}, .TexCoord = {1, 0}, .Normal = {0, 0, -1}, .Color = {1, 1, 0, 1}},
			{.Position = {s, -s, -s}, .TexCoord = {1, 1}, .Normal = {0, 0, -1}, .Color = {1, 1, 0, 1}},
			{.Position = {-s, -s, -s}, .TexCoord = {0, 1}, .Normal = {0, 0, -1}, .Color = {1, 1, 0, 1}},

			// left
			{.Position = {-s, -s, -s}, .TexCoord = {0, 0}, .Normal = {-1, 0, 0}, .Color = {0, 1, 0, 1}},
			{.Position = {-s, -s, s}, .TexCoord = {1, 0}, .Normal = {-1, 0, 0}, .Color = {0, 1, 0, 1}},
			{.Position = {-s, s, s}, .TexCoord = {1, 1}, .Normal = {-1, 0, 0}, .Color = {0, 1, 0, 1}},
			{.Position = {-s, s, -s}, .TexCoord = {0, 1}, .Normal = {-1, 0, 0}, .Color = {0, 1, 0, 1}},

			// right
			{.Position = {s, -s, -s}, .TexCoord = {0, 0}, .Normal = {1, 0, 1}, .Color = {0, 1, 1, 1}},
			{.Position = {s, s, -s}, .TexCoord = {1, 0}, .Normal = {1, 0, 1}, .Color = {0, 1, 1, 1}},
			{.Position = {s, s, s}, .TexCoord = {1, 1}, .Normal = {1, 0, 1}, .Color = {0, 1, 1, 1}},
			{.Position = {s, -s, s}, .TexCoord = {0, 1}, .Normal = {1, 0, 1}, .Color = {0, 1, 1, 1}},

			// top
			{.Position = {-s, s, -s}, .TexCoord = {0, 0}, .Normal = {0, 1, 0}, .Color = {0, 0, 1, 1}},
			{.Position = {-s, s, s}, .TexCoord = {1, 0}, .Normal = {0, 1, 0}, .Color = {0, 0, 1, 1}},
			{.Position = {s, s, s}, .TexCoord = {1, 1}, .Normal = {0, 1, 0}, .Color = {0, 0, 1, 1}},
			{.Position = {s, s, -s}, .TexCoord = {0, 1}, .Normal = {0, 1, 0}, .Color = {0, 0, 1, 1}},

			// bottom
			{.Position = {s, -s, -s}, .TexCoord = {0, 0}, .Normal = {0, -1, 0}, .Color = {1, 0, 1, 1}},
			{.Position = {s, -s, s}, .TexCoord = {1, 0}, .Normal = {0, -1, 0}, .Color = {1, 0, 1, 1}},
			{.Position = {-s, -s, s}, .TexCoord = {1, 1}, .Normal = {0, -1, 0}, .Color = {1, 0, 1, 1}},
			{.Position = {-s, -s, -s}, .TexCoord = {0, 1}, .Normal = {0, -1, 0}, .Color = {1, 0, 1, 1}},
		};

		static std::vector<uint32_t> indces = {
			0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 8, 9, 10, 10, 11, 8, 12, 13, 14, 14, 15, 12, 16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20,
		};

		MeshUtils::CalculateTangentsAndBitTangents(vertices.data(), vertices.size());

		FMeshData data{};
		data.Vertices = vertices;
		data.Indices = indces;
		data.MaterialCount = 1;

		auto &submesh = data.SubMeshes.emplace_back();
		submesh.StartIndex = 0;
		submesh.StartVertex = 0;
		submesh.IndexCount = (uint32_t)data.Indices.size();
		submesh.MaterialIndex = 0;
		submesh.Bounds = AABB(vertices[7].Position, vertices[2].Position);

		return CreateStatic(data);
	}

	Ref<StaticMesh> MeshFactory::CreateSphere(float radius, uint32_t sectors, uint32_t stacks)
	{
		std::vector<FVertex> vertices;
		std::vector<uint32_t> indices;

		float lengthInv = 1.f / radius;

		for (unsigned i = 0; i <= stacks; i++)
		{
			float V = i / (float)stacks;
			float phi = V * PI;

			for (unsigned j = 0; j <= sectors; j++)
			{
				float U = j / (float)sectors;
				float theta = U * (PI * 2);

				float x = cosf(theta) * sinf(phi);
				float y = cosf(phi);
				float z = sinf(theta) * sinf(phi);

				float s = 1.0f - ((float)j / sectors);
				float t = 1.0f - ((float)i / stacks);

				float nx = x * lengthInv;
				float ny = y * lengthInv;
				float nz = z * lengthInv;

				FVertex vertex;
				vertex.Position = glm::vec3{x, y, z} * radius;
				vertex.Normal = {nx, ny, nz};
				vertex.TexCoord = {s, t};

				vertices.push_back(vertex);
			}
		}

		const unsigned stride = sectors + 1;
		for (unsigned stack = 0; stack < stacks; stack++)
		{
			for (unsigned sector = 0; sector < sectors; sector++)
			{
				const unsigned i = stack * stride + sector;
				indices.push_back(i);
				indices.push_back(i + 1);
				indices.push_back(i + stride);

				indices.push_back(i + 1);
				indices.push_back(i + stride + 1);
				indices.push_back(i + stride);
			}
		}

		MeshUtils::CalculateTangentsAndBitTangents(vertices.data(), vertices.size());

		FMeshData data{};
		data.Vertices = vertices;
		data.Indices = indices;
		data.MaterialCount = 1;

		auto &submesh = data.SubMeshes.emplace_back();
		submesh.StartIndex = 0;
		submesh.StartVertex = 0;
		submesh.IndexCount = (uint32_t)data.Indices.size();
		submesh.MaterialIndex = 0;
		submesh.Bounds = AABB(glm::vec3{-radius}, glm::vec3{radius});

		return CreateStatic(data);
	}

	Ref<StaticMesh> MeshFactory::CreatePlane(float x, float y, uint32_t res)
	{
		float w = x * .5f;
		float h = y * .5f;
		const auto normal = glm::vec3(0, 1, 0);
		const uint32_t divisions = res == 0 ? 1 : res;
		const uint32_t stride = divisions + 1;
		std::vector<FVertex> vertices;
		std::vector<uint32_t> indices;
		vertices.reserve(static_cast<size_t>(stride) * stride);
		indices.reserve(static_cast<size_t>(divisions) * divisions * 6);

		for (uint32_t row = 0; row <= divisions; row++)
		{
			const float v = static_cast<float>(row) / divisions;
			for (uint32_t column = 0; column <= divisions; column++)
			{
				const float u = static_cast<float>(column) / divisions;
				vertices.push_back(FVertex{
					.Position = {-w + x * u, 0, h - y * v},
					.TexCoord = {u, 1.f - v},
					.Normal = normal,
				});
			}
		}

		for (uint32_t row = 0; row < divisions; row++)
		{
			for (uint32_t column = 0; column < divisions; column++)
			{
				const uint32_t topLeft = row * stride + column;
				const uint32_t topRight = topLeft + 1;
				const uint32_t bottomLeft = topLeft + stride;
				const uint32_t bottomRight = bottomLeft + 1;

				indices.insert(indices.end(), {topLeft, topRight, bottomRight, bottomRight, bottomLeft, topLeft});
			}
		}

		FMeshData data;
		data.Indices = indices;
		data.Vertices = vertices;
		data.SubMeshes.push_back(FSubMesh{.StartVertex = 0, .StartIndex = 0, .IndexCount = static_cast<uint32_t>(indices.size()), .MaterialIndex = 0, .Bounds = {{-w, 0, -h}, {w, 0, h}}});
		data.MaterialCount = 1;

		return CreateStatic(data);
	}

	SkeletonPtr SkeletonFactory::Create(const BoneInfo &boneInfo, const SkeletalNode &root)
	{
		return CreateResource<Skeleton>(boneInfo, root);
	}

	SkeletalAnimationPtr SkeletalAnimationFactory::Create(const DecodedAnimation &decoded)
	{
		return CreateResource<SkeletalAnimation>(decoded.Duration, decoded.TicksPerSecond, decoded.Frames);
	}

	SkeletalAnimationPtr SkeletalAnimationFactory::Create(float duration, float ticksPerSecond, const SkeletalAnimation::Frames &frames)
	{
		return CreateResource<SkeletalAnimation>(duration, ticksPerSecond, frames);
	}

} // namespace BHive