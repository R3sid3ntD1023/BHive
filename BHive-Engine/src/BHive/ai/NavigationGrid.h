#pragma once

#include "core/Core.h"
#include "gfx/mesh/MeshData.h"
#include <random>

namespace BHive
{
	struct NavCell
	{
		glm::vec3 Position;
		float Height;
		float Slope;
		bool Walkable;
	};

	class BHIVE_API NavigationGrid
	{
	public:
		int Width = 0;
		int Height = 0;
		float CellSize = 10.0f;
		glm::vec2 Origin{0, 0};

		void Initialize();

		void AddObstacle(const glm::vec3 &position, float radius, float agentRadius);

		// Axis-aligned footprint (world-space half extents).
		void AddBoxObstacle(const glm::vec3 &position, float halfX, float halfZ, float agentRadius);

		glm::ivec2 WorldToGrid(const glm::vec3 &worldPos) const;

		glm::vec3 GridToWorld(int x, int y) const;

		bool IsValid(int x, int y) const;

		bool IsWalkable(int x, int y) const;

		NavCell &GetCell(int x, int y) { return mCells[y * Width + x]; }

		// Region id of a walkable cell (-1 if blocked); cells in the same region are mutually reachable.
		int Region(int x, int y) const;

		bool Connected(int x0, int y0, int x1, int y1) const;

		// Uniformly picks a walkable cell connected to `center` within [minRadius, radius] (metres), like UE's
		// GetRandomReachablePointInRadius. Snaps to the nearest walkable cell if `center` sits on a blocked one.
		// Returns false when nothing is reachable.
		bool RandomReachablePoint(const glm::vec3 &center, float radius, float minRadius, std::mt19937 &rng, glm::vec3 &out) const;

		// Renderable surface over the walkable area: one vertex per cell (uv.x = slope 0..1), a quad per fully walkable 2x2 block.
		// Call after Initialize and any obstacles; submit the result to the RenderSystem.
		FMeshData BuildMesh(float lift = 0.15f) const;

	private:
		void BuildRegions() const;

		mutable std::vector<int> mRegions;
		mutable bool mRegionsDirty = true;
		std::vector<NavCell> mCells;
	};
} // namespace BHive