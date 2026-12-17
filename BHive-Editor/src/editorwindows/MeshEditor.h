#pragma once

#include "TAssetEditor.h"
#include "gfx/cameras/EditorCamera.h"
#include "gfx/mesh/BaseMesh.h"
#include "gfx/cameras/EditorCameraController.h"
#include "gfx/material/MaterialTable.h"

namespace BHive
{
	class MeshEditor : public TAssetEditor<BaseMesh>
	{
	public:
		MeshEditor();

		void OnUpdateContent() override;

	private:
		EditorCamera mCamera;
		EditorCameraController mController;
		glm::vec2 mViewportSize{300, 300};
		glm::vec2 mViewportPanelSize{300, 300};
		Ref<class SceneRenderer> mSceneRenderer;
	};
} // namespace BHive