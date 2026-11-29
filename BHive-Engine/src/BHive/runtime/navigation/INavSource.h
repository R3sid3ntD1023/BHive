#pragma once

namespace BHive
{
	class NavigationGrid;

	class INavTerrainSource
	{
	public:
		virtual ~INavTerrainSource() = default;

		virtual void Generate(NavigationGrid &grid) const = 0;
	};

	class INavModifier
	{
	public:
		virtual ~INavModifier() = default;

		virtual void Apply(NavigationGrid &grid) const = 0;
	};
}; // namespace BHive