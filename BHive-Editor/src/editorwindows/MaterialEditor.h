#pragma once

#include "TAssetEditor.h"
#include "gfx/cameras/EditorCamera.h"
#include "gfx/material/Material.h"
#include "gfx/cameras/EditorCameraController.h"
#include "gfx/material/MaterialTable.h"

namespace BHive
{
	class SceneRenderer;
	class Material;
	class StaticMesh;

	class MaterialEditor : public TAssetEditor<Material>
	{
	public:
		MaterialEditor();

	protected:
		virtual void OnUpdateContent() override;

		void OnSetContext(Ref<Material> material) override;

	private:
		EditorCamera mCamera;
		EditorCameraController mController;
		Ref<StaticMesh> mSphere;
		Ref<Material> mMaterial;
		glm::vec2 mViewportSize{300, 300};
		glm::vec2 mViewportPanelSize{300, 300};

		Ref<SceneRenderer> mSceneRenderer;
		MaterialTable mMaterials{1};
	};
} // namespace BHive
