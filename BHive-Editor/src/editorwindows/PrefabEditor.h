#pragma once

#include "TAssetEditor.h"
#include "runtime/prefab/Prefab.h"
#include "windows/SceneHeirarchyWindow.h"

namespace BHive
{
	struct PrefabEditor : public TAssetEditor<Prefab>
	{
	protected:
		void OnUpdateContent() override;
		void OnSetContext(Ref<Prefab> asset) override;

	private:
		ImSceneHierarchy mSceneHierarchy;
	};
} // namespace BHive