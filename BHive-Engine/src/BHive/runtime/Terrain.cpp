#include "Terrain.h"
#include "gfx/Texture.h"

namespace BHive
{

	template <typename Ar>
	void TerrainAsset::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(Parameters), MAKE_NVP(Heights), MAKE_NVP(HeightResolution), MAKE_NVP(WeightMaps), MAKE_NVP(Holes));
	}

	Terrain::Terrain(Ref<TerrainAsset> asset)
		: mAsset(asset)
	{
	}

	float Terrain::Slope(float x, float z) const
	{
		auto n = Normal(x, z);
		auto ndotu = glm::dot(n, glm::vec3(0.0f, 1.0f, 0.0f));
		return glm::degrees(glm::acos(ndotu));
	}

	float Terrain::Height(float x, float z) const
	{
		if (!mAsset)
			return 0.0f;

		auto const &params = mAsset->Parameters;
		auto const res = mAsset->HeightResolution;

		if (res.x == 0 || res.y == 0)
			return 0.0f;

		float u = (x + params.WorldHalfSize) / (params.WorldHalfSize * 2);
		float v = (z + params.WorldHalfSize) / (params.WorldHalfSize * 2);

		u = std::clamp(u, 0.0f, 1.0f);
		v = std::clamp(v, 0.0f, 1.0f);

		const float px = u * (res.x - 1);
		const float pz = v * (res.y - 1);
		const uint32_t x0 = static_cast<uint32_t>(px);
		const uint32_t z0 = static_cast<uint32_t>(pz);
		const uint32_t x1 = std::min(x0 + 1, res.x - 1);
		const uint32_t z1 = std::min(z0 + 1, res.y - 1);
		const float tx = px - x0;
		const float tz = pz - z0;

		float h00 = SampleHeightPixel(x0, z0);
		float h10 = SampleHeightPixel(x1, z0);
		float h01 = SampleHeightPixel(x0, z1);
		float h11 = SampleHeightPixel(x1, z1);

		const float top = glm::mix(h00, h10, tx);
		const float bottom = glm::mix(h01, h11, tx);
		return glm::mix(top, bottom, tz);
	}

	float Terrain::SampleHeightPixel(uint32_t x, uint32_t z) const
	{
		if (!mAsset)
			return 0.0f;

		auto res = mAsset->HeightResolution;

		x = std::min(x, res.x - 1);
		z = std::min(z, res.y - 1);

		constexpr float maxHeightSample = 255.0f;
		int16_t h = mAsset->Heights[z * res.x + x];
		float normalized = float(h) / maxHeightSample;
		return (normalized - 0.5f) * 2.0f * mAsset->Parameters.Scale;
	}

	glm::vec3 Terrain::Normal(float x, float z) const
	{
		float hL = Height(x - 0.5f, z);
		float hR = Height(x + 0.5f, z);
		float hD = Height(x, z - 0.5f);
		float hU = Height(x, z + 0.5f);
		const float dhdx = hR - hL;
		const float dhdz = hU - hD;
		return glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));
	}

	bool Terrain::IsWalkable(float x, float z) const
	{
		return IsSlopeWalkable(Slope(x, z));
	}

	bool Terrain::IsSlopeWalkable(float slope) const
	{
		if (slope < 0.0f || slope > 180.0f || !mAsset)
			return false;

		bool slopeOk = slope <= mAsset->Parameters.MaxSlope;

		return slopeOk;
	}

	FMeshData Terrain::BuildMesh()
	{
		FMeshData m;
		if (!mAsset)
			return m;

		auto const &params = mAsset->Parameters;
		const auto res = params.Resolution;
		const auto texRes = mAsset->HeightResolution;

		if (texRes.x == 0 || texRes.y == 0 || mAsset->Heights.empty())
			return m;

		const uint32_t vertexCount = (res + 1) * (res + 1);
		m.Vertices.resize(vertexCount);

		const float terrainSize = params.WorldHalfSize * 2.0f;
		const float step = 2.0f * params.WorldHalfSize / res;
		const auto &heights = mAsset->Heights;
		const float scale = params.Scale;
		const auto sampleHeight = [&heights, texRes, scale](uint32_t x, uint32_t z)
		{
			x = std::min(x, texRes.x - 1);
			z = std::min(z, texRes.y - 1);
			return (static_cast<float>(heights[z * texRes.x + x]) / 255.0f - 0.5f) * 2.0f * scale;
		};

		glm::vec3 minBound(std::numeric_limits<float>::max()), maxBound(std::numeric_limits<float>::lowest());

		//
		// Pass 1:
		// Build positions/uvs
		//

		for (int z = 0; z <= res; ++z)
		{
			for (int x = 0; x <= res; ++x)
			{
				const uint32_t vertexIndex = z * (res + 1) + x;

				float u = float(x) / res;
				float v = float(z) / res;
				const uint32_t hx = uint32_t(u * (texRes.x - 1));
				const uint32_t hz = uint32_t(v * (texRes.y - 1));

				float h = sampleHeight(hx, hz);
				float worldX = -params.WorldHalfSize + float(x) * step;
				float worldZ = -params.WorldHalfSize + float(z) * step;

				float hL = sampleHeight(std::max(hx, 1u) - 1, hz);
				float hR = sampleHeight(std::min(hx + 1, texRes.x) - 1, hz);
				float hD = sampleHeight(hx, std::max(hz, 1u) - 1);
				float hU = sampleHeight(hx, std::min(hz + 1, texRes.y - 1));

				float dx = terrainSize / float(res);
				float dz = terrainSize / float(res);
				float dhdx = (hR - hL) / (2.0f * dx);
				float dhdz = (hU - hD) / (2.0f * dz);

				FVertex &vertex = m.Vertices[vertexIndex];
				vertex.Position = {worldX, h, worldZ};
				vertex.Normal = glm::normalize(glm::vec3(-dhdx, 1.0f, -dhdz));
				vertex.TexCoord = {u, v};
				vertex.Tangent = glm::normalize(glm::vec3(1.0f, dhdx, 0.0f));

				minBound = glm::min(minBound, vertex.Position);
				maxBound = glm::max(maxBound, vertex.Position);
			}
		}

		//
		// Pass 2:
		// Build indices and accumulate face normals
		//

		m.Indices.reserve(res * res * 6);
		const uint32_t stride = res + 1;

		for (int z = 0; z < res; ++z)
		{
			for (int x = 0; x < res; ++x)
			{
				uint32_t a = z * stride + x;
				uint32_t b = a + stride;
				uint32_t c = b + 1;
				uint32_t d = a + 1;

				m.Indices.emplace_back(a);
				m.Indices.emplace_back(b);
				m.Indices.emplace_back(c);
				m.Indices.emplace_back(a);
				m.Indices.emplace_back(c);
				m.Indices.emplace_back(d);

				{
					auto &p0 = m.Vertices[a].Position;
					auto &p1 = m.Vertices[b].Position;
					auto &p2 = m.Vertices[c].Position;

					glm::vec3 n = glm::cross(p1 - p0, p2 - p0);
					if (glm::length2(n) > 0.0f)
						n = glm::normalize(n);

					m.Vertices[a].Normal += n;
					m.Vertices[b].Normal += n;
					m.Vertices[c].Normal += n;
				}

				{
					auto &p0 = m.Vertices[a].Position;
					auto &p1 = m.Vertices[c].Position;
					auto &p2 = m.Vertices[d].Position;

					glm::vec3 n = glm::cross(p1 - p0, p2 - p0);
					if (glm::length2(n) > 0.0f)
						n = glm::normalize(n);

					m.Vertices[a].Normal += n;
					m.Vertices[c].Normal += n;
					m.Vertices[d].Normal += n;
				}
			}
		}

		for (auto &v : m.Vertices)
		{
			if (glm::length2(v.Normal) > 0.0f)
				v.Normal = glm::normalize(v.Normal);
			else
			{
				v.Normal = glm::vec3(0, 1, 0);
			}

			glm::vec3 tangent = glm::cross(glm::vec3(0, 0, 1), v.Normal);

			if (glm::length2(tangent) < 0.000001f)
			{
				tangent = glm::cross(glm::vec3(1, 0, 0), v.Normal);
			}

			v.Tangent = glm::normalize(tangent);
		}

		auto &s = m.SubMeshes.emplace_back();
		s.MaterialIndex = 0;
		s.IndexCount = m.Indices.size();
		s.StartIndex = 0;
		s.StartVertex = 0;
		s.Bounds = AABB(minBound, maxBound);
		return m;
	}

	void Terrain::GenerateShoreMap(const FShoreParameters &shoreParams)
	{
		if (mShoreMap && mShoreParameters == shoreParams)
			return;

		const auto size = shoreParams.Size;
		const float extent = shoreParams.Extent;
		if (size <= 0 || extent <= 0.0f)
		{
			LOG_ERROR("Cannot generate shore map with size {} and extent {}", size, extent);
			return;
		}

		std::vector<float> heights(static_cast<size_t>(size) * size);
		for (int j = 0; j < size; ++j)
			for (int i = 0; i < size; ++i)
			{
				const float u = (static_cast<float>(i) + 0.5f) / static_cast<float>(size);
				const float v = (static_cast<float>(j) + 0.5f) / static_cast<float>(size);
				const float x = shoreParams.Center.x + (u - 0.5f) * extent;
				const float z = shoreParams.Center.y + (v - 0.5f) * extent;
				heights[static_cast<size_t>(j) * size + i] = Height(x, z);
			}

		FTextureCreateInfo texInfo{};
		texInfo.Format = EFormat::R32F;
		texInfo.WrapMode = EWrapMode::CLAMP_TO_EDGE;
		texInfo.MinFilter = EMinFilter::LINEAR;
		texInfo.MagFilter = EMagFilter::LINEAR;

		ByteBuffer data(heights.data(), heights.size() * sizeof(float));
		mShoreMap = CreateRef<Texture2D>(glm::vec2(size, size), texInfo, data);
		mShoreParameters = shoreParams;
	}

	REFLECT(FTerrainParameters)
	{
		BEGIN_REFLECT(FTerrainParameters)
		REFLECT_PROPERTY(MaxSlope) REFLECT_PROPERTY(WorldHalfSize) REFLECT_PROPERTY(Scale) REFLECT_PROPERTY(Resolution);
	}

	REFLECT(TerrainAsset)
	{
		BEGIN_REFLECT(TerrainAsset)
		REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Parameters) REFLECT_PROPERTY(Heights) REFLECT_PROPERTY(HeightResolution) REFLECT_PROPERTY(WeightMaps) REFLECT_PROPERTY(Holes);
	}

	void TerrainImporter::Import(TerrainAsset &asset, const std::filesystem::path &path)
	{
		auto tex = TextureImporter::FromFile(path);

		asset.HeightResolution = tex.Size;
		asset.Heights.resize(tex.Size.x * tex.Size.y);

		for (uint32_t y = 0; y < tex.Size.y; ++y)
		{
			for (uint32_t x = 0; x < tex.Size.x; ++x)
			{
				size_t src = (y * tex.Size.x + x) * 4;

				uint8_t h8 = tex.Data[src];
				asset.Heights[y * tex.Size.x + x] = static_cast<int16_t>(h8);
			}
		}
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::TerrainAsset)