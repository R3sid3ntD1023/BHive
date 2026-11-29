#pragma once

#include "runtime/navigation/NavigationGrid.h"
#include "runtime/navigation/INavSource.h"

namespace BHive
{
	class INavSource;

	class NavigationSystem
	{
	public:
		void Register(INavTerrainSource *source)
		{
			mTerrainSources.insert(source);
			mDirty = true;
		}

		void UnRegister(INavTerrainSource *source)
		{
			mTerrainSources.erase(source);
			mDirty = true;
		}

		void Register(INavModifier *modifier)
		{
			mModifiers.insert(modifier);
			mDirty = true;
		}

		void UnRegister(INavModifier *modifier)
		{
			mModifiers.erase(modifier);
			mDirty = true;
		}

		void ReBuild()
		{
			if (!mDirty)
				return;

			for (auto s : mTerrainSources)
			{
				s->Generate(mGrid);
			}

			for (auto m : mModifiers)
				m->Apply(mGrid);

			mDirty = false;
		}

		NavigationGrid &GetGrid() { return mGrid; }

	private:
		std::unordered_set<INavTerrainSource *> mTerrainSources;
		std::unordered_set<INavModifier *> mModifiers;
		NavigationGrid mGrid;
		bool mDirty = false;
	};
} // namespace BHive