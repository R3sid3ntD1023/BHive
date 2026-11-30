#include "NavigationGrid.h"

namespace BHive
{
	void NavigationGrid::Initialize()
	{
		mCells.resize(Width * Height);
		mRegionsDirty = true;
	}

	bool NavigationGrid::RandomReachablePoint(const glm::vec3 &center, float radius, float minRadius, std::mt19937 &rng, glm::vec3 &out) const
	{
		if (Width <= 0 || Height <= 0)
			return false;

		glm::ivec2 start = WorldToGrid(center);
		if (!IsWalkable(start.x, start.y))
		{
			// Snap to the closest walkable cell in growing rings (agent hugging an obstacle edge).
			bool found = false;
			for (int ring = 1; ring <= 4 && !found; ++ring)
			{
				float best = std::numeric_limits<float>::max();
				for (int dy = -ring; dy <= ring; ++dy)
				{
					for (int dx = -ring; dx <= ring; ++dx)
					{
						if (std::max(std::abs(dx), std::abs(dy)) != ring || !IsWalkable(start.x + dx, start.y + dy))
							continue;
						const float d = float(dx * dx + dy * dy);
						if (d < best)
						{
							best = d;
							out = {float(start.x + dx), 0.0f, float(start.y + dy)};
							found = true;
						}
					}
				}
			}
			if (!found)
				return false;
			start = {int(out.x), int(out.z)};
		}

		const int region = Region(start.x, start.y);
		if (region < 0)
			return false;

		const glm::ivec2 c = WorldToGrid(center);
		const int reach = int(std::ceil(radius / CellSize));
		const float r2 = radius * radius;
		const float minR2 = minRadius * minRadius;

		// Reservoir sampling: one pass, uniform over qualifying cells, no allocation.
		int seen = 0;
		int pick = -1;
		for (int y = std::max(c.y - reach, 0); y <= std::min(c.y + reach, Height - 1); ++y)
		{
			for (int x = std::max(c.x - reach, 0); x <= std::min(c.x + reach, Width - 1); ++x)
			{
				int idx = y * Width + x;

				const float dx = float(x - c.x) * CellSize;
				const float dy = float(y - c.y) * CellSize;
				const float d2 = dx * dx + dy * dy;
				if (d2 > r2 || d2 < minR2 || mRegions[y * Width + x] != region)
					continue;
				++seen;
				if (std::uniform_int_distribution<int>(1, seen)(rng) == 1)
				{
					pick = idx;
				}
			}
		}
		if (seen == 0)
			return false;

		if (pick < 0)
			return false;

		out = mCells[pick].Position;

		return true;
	}

	FMeshData NavigationGrid::BuildMesh(float lift) const
	{
		FMeshData mesh;
		if (Width < 2 || Height < 2)
			return mesh;

		glm::vec3 min(std::numeric_limits<float>::max());
		glm::vec3 max(std::numeric_limits<float>::lowest());

		mesh.Vertices.reserve(mCells.size());
		for (const NavCell &c : mCells)
		{
			FVertex v{};
			v.Position = c.Position + glm::vec3(0.0f, lift, 0.0f);
			v.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
			v.TexCoord = glm::vec2(std::clamp(c.Slope * 2.0f, 0.0f, 1.0f), 0.0f);
			v.Tangent = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
			mesh.Vertices.push_back(v);

			min = glm::min(v.Position, min);
			max = glm::max(v.Position, max);
		}

		for (int y = 0; y < Height - 1; ++y)
		{
			for (int x = 0; x < Width - 1; ++x)
			{
				const uint32_t i00 = y * Width + x;
				const uint32_t i10 = i00 + 1;
				const uint32_t i01 = i00 + Width;
				const uint32_t i11 = i01 + 1;
				if (!(mCells[i00].Walkable && mCells[i10].Walkable && mCells[i01].Walkable && mCells[i11].Walkable))
					continue;
				mesh.Indices.insert(mesh.Indices.end(), {i00, i01, i10, i10, i01, i11});
			}
		}

		auto &s = mesh.SubMeshes.emplace_back();
		s.IndexCount = mesh.Indices.size();
		s.StartIndex = 0;
		s.StartVertex = 0;
		s.MaterialIndex = 0;
		s.Bounds = {min, max};
		return mesh;
	}

	void NavigationGrid::AddObstacle(const glm::vec3 &position, float radius, float agentRadius)
	{
		mRegionsDirty = true;
		auto gridPos = WorldToGrid(position);
		const float reach = radius + agentRadius;
		int radiusInCells = static_cast<int>(std::ceil(reach / CellSize));
		for (int y = gridPos.y - radiusInCells; y <= gridPos.y + radiusInCells; ++y)
		{
			for (int x = gridPos.x - radiusInCells; x <= gridPos.x + radiusInCells; ++x)
			{
				if (!IsValid(x, y))
				{
					continue;
				}

				float dx = float(x - gridPos.x);
				float dy = float(y - gridPos.y);
				float d = std::sqrt(dx * dx + dy * dy) * CellSize;
				if (d <= reach)
					mCells[y * Width + x].Walkable = false;
			}
		}
	}

	void NavigationGrid::AddBoxObstacle(const glm::vec3 &position, float halfX, float halfZ, float agentRadius)
	{
		mRegionsDirty = true;
		const glm::ivec2 lo = WorldToGrid(position - glm::vec3(halfX + agentRadius, 0.0f, halfZ + agentRadius));
		const glm::ivec2 hi = WorldToGrid(position + glm::vec3(halfX + agentRadius, 0.0f, halfZ + agentRadius));
		for (int y = lo.y; y <= hi.y; ++y)
			for (int x = lo.x; x <= hi.x; ++x)
				if (IsValid(x, y))
					mCells[y * Width + x].Walkable = false;
	}

	void NavigationGrid::BuildRegions() const
	{
		mRegionsDirty = false;
		mRegions.assign(size_t(Width) * Height, -1);

		std::vector<int> stack;
		int nextRegion = 0;
		for (int start = 0; start < Width * Height; ++start)
		{
			if (!mCells[start].Walkable || mRegions[start] != -1)
				continue;

			mRegions[start] = nextRegion;
			stack.push_back(start);
			while (!stack.empty())
			{
				const int cur = stack.back();
				stack.pop_back();
				const int cx = cur % Width;
				const int cy = cur / Width;
				const int nx[4] = {cx + 1, cx - 1, cx, cx};
				const int ny[4] = {cy, cy, cy + 1, cy - 1};
				for (int i = 0; i < 4; ++i)
				{
					if (!IsWalkable(nx[i], ny[i]))
						continue;
					const int n = ny[i] * Width + nx[i];
					if (mRegions[n] != -1)
						continue;
					mRegions[n] = nextRegion;
					stack.push_back(n);
				}
			}
			++nextRegion;
		}
	}

	int NavigationGrid::Region(int x, int y) const
	{
		if (!IsValid(x, y))
			return -1;
		if (mRegionsDirty)
			BuildRegions();
		return mRegions[y * Width + x];
	}

	bool NavigationGrid::Connected(int x0, int y0, int x1, int y1) const
	{
		const int a = Region(x0, y0);
		return a >= 0 && a == Region(x1, y1);
	}

	glm::ivec2 NavigationGrid::WorldToGrid(const glm::vec3 &worldPos) const
	{
		// query is used to get the height of the terrain if needed

		int x = int((worldPos.x + Origin.x) / CellSize);
		int y = int((worldPos.z + Origin.y) / CellSize);
		return glm::ivec2(x, y);
	}

	glm::vec3 NavigationGrid::GridToWorld(int x, int y) const
	{
		glm::vec3 worldPos;
		worldPos.x = -Origin.x + (x + 0.5f) * CellSize;
		worldPos.z = -Origin.y + (y + 0.5f) * CellSize;
		worldPos.y = 0.f;

		return worldPos;
	}

	bool NavigationGrid::IsValid(int x, int y) const
	{
		return x >= 0 && x < Width && y >= 0 && y < Height && mCells.size() > x * y;
	}

	bool NavigationGrid::IsWalkable(int x, int y) const
	{
		if (!IsValid(x, y))
			return false;

		int index = y * Width + x;
		return mCells[index].Walkable;
	}
} // namespace BHive