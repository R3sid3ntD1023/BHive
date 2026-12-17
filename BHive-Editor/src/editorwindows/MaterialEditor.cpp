#include "MaterialEditor.h"
#include "gfx/factories/MeshFactory.h"
#include "gfx/renderers/Renderer.h"
#include "gfx/renderers/SceneRenderer.h"
#include "gfx/renderers/Renderer.h"
#include "gfx/imgui/IImGuiProvider.h"
#include "gfx/renderers/Lights.h"
#include "core/Time.h"

namespace BHive
{
	MaterialEditor::MaterialEditor()
	{
		if (!mSphere)
		{
			mSphere = CreateSphere(1.0f, 64u, 64u);
		}

		mCamera = EditorCamera(45.0f, 1.f, 0.01f, 1000.f);
		mController.SetCamera(&mCamera);

		mSceneRenderer = CreateRef<SceneRenderer>();
		mSceneRenderer->Init({300, 300});
	}

	void MaterialEditor::OnUpdateContent()
	{
		mController.Update((Time::DeltaTime()));

		if ((mViewportPanelSize.x != mViewportSize.x || mViewportPanelSize.y != mViewportSize.y) && mViewportPanelSize.x != 0 && mViewportPanelSize.y != 0)
		{
			mSceneRenderer->Resize(mViewportPanelSize);
			mViewportSize = mViewportPanelSize;
			mCamera.Resize(mViewportSize.x, mViewportSize.y);
		}

		FMeshSubmissionRequest info{};
		info.Mesh = mSphere;
		info.Materials = mMaterials;

		mSceneRenderer->Begin(mCamera.GetProjection(), mCamera.GetView());
		DirectionalLight light;
		light.SetColor(FColor::White).SetDirection({-1, -.5f, 0}).SetIntensity(1.f);
		mSceneRenderer->Submit(light);
		mSceneRenderer->SubmitMesh(info);
		Renderer::Get().Line.DrawGrid(FGrid{.color = 0xffffffff, .stepcolor = 0xffffffff});
		mSceneRenderer->End();

		// imgui
		ImGui::BeginTable("##content", 2);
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

	void MaterialEditor::OnSetContext(Ref<Material> asset)
	{
		/*	mTempMaterialAsset = asset->Clone();*/
		mMaterials.Set(0, asset);
	}

	/*bool MaterialEditor::OnSave(const std::filesystem::path &path)
	{
		auto original_ptr = mAsset.get();
		*original_ptr = *mTempMaterialAsset.get();
		return TAssetEditor::OnSave(path);
	}

	Ref<Material> MaterialEditor::GetEditedAssetOverride() const
	{
		return mTempMaterialAsset;
	}*/
} // namespace BHive
