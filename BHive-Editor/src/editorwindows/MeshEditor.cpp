#include "MeshEditor.h"
#include "gfx/animation/SkeletalPose.h"
#include "gfx/animation/Skeleton.h"
#include "gfx/mesh/SkeletalMesh.h"
#include "gfx/mesh/StaticMesh.h"
#include "gfx/renderers/SceneRenderer.h"
#include "gfx/renderers/Renderer.h"
#include "gfx/renderers/Lights.h"
#include "gfx/imgui/IImGuiProvider.h"
#include "core/Time.h"

namespace BHive
{
	MeshEditor::MeshEditor()
	{
		mCamera = EditorCamera(45.0f, 1.0f, .01f, 1000.f);

		mSceneRenderer = CreateRef<SceneRenderer>();
		mSceneRenderer->Init({300, 300});
		mController.SetCamera(&mCamera);
	}

	void MeshEditor::OnUpdateContent()
	{
		mController.Update(Time::DeltaTime());

		if ((mViewportPanelSize.x != mViewportSize.x || mViewportPanelSize.y != mViewportSize.y) && mViewportPanelSize.x != 0 && mViewportPanelSize.y != 0)
		{
			mViewportSize = mViewportPanelSize;
			mCamera.Resize(mViewportSize.x, mViewportSize.y);
			mSceneRenderer->Resize(mViewportPanelSize);
		}

		mSceneRenderer->Begin(mCamera.GetProjection(), mCamera.GetView());
		Renderer::Get().Line.DrawGrid(FGrid{.color = 0xffffffff, .stepcolor = 0xffffffff});
		DirectionalLight light;
		light.SetColor(FColor::White).SetDirection({0, 0, -1}).SetIntensity(1.f);
		mSceneRenderer->Submit(light);

		FMeshSubmissionRequest info{};
		if (auto skeletal_mesh = Cast<SkeletalMesh>(mAsset))
		{
			info.Mesh = skeletal_mesh;
			// info.Materials = mMaterials;
			info.BoneTransforms = skeletal_mesh->GetDefaultPose()->GetTransformsJointSpace();
		}
		else if (auto static_mesh = Cast<StaticMesh>(mAsset))
		{
			info.Mesh = static_mesh;
			// info.Materials = mMaterials;
		}

		mSceneRenderer->SubmitMesh(info);

		mSceneRenderer->End();

		// imgui
		ImGui::BeginTable("##content", 2, ImGuiTableFlags_Resizable);
		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		auto texture = mSceneRenderer->GetOutput();

		if (ImGui::BeginChild("##viewer", {0, 0}, ImGuiChildFlags_ResizeY))
		{
			auto size = ImGui::GetContentRegionAvail();

			if (texture)
				ImGui::Image((ImTextureID)IImGuiTextureProvider::GetID(*texture), size, {0, 1}, {1, 0});

			mViewportPanelSize = {size.x, size.y};
		}

		ImGui::EndChild();

		ImGui::TableNextColumn();

		TAssetEditor::OnUpdateContent();

		ImGui::EndTable();
	}

} // namespace BHive
