#include "TextureEditor.h"
#include "asset/EditorAssetManager.h"
#include "core/platform/Platform.h"
#include "gfx/imgui/IImGuiProvider.h"

namespace BHive
{
	void TextureEditor::OnUpdateContent()
	{
		if (mAsset)
		{
			ImGui::BeginTable("##Table", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			if (ImGui::BeginChild("##Image"))
			{
				auto size = ImGui::GetContentRegionAvail();
				auto ratio = mAsset->GetAspectRatio();
				auto texture_size = size * ImVec2{1, ratio};

				ImGui::SetCursorPos((size - texture_size) * .5f);
				ImGui::Image((ImTextureID)IImGuiTextureProvider::GetID(*mAsset), texture_size, {0, 1}, {1, 0});

				ImGui::EndChild();
			}

			ImGui::TableNextColumn();

			TAssetEditor::OnUpdateContent();

			// Creates subtexture from texture
			ImGui::SeparatorText("Create SubTexture");

			if (ImGui::BeginChild("Create SubTexture"))
			{
				Inspect::get().inspect("Offset", this, mSubTexture.Offset);
				Inspect::get().inspect("Size", this, mSubTexture.Size);

				if (ImGui::Button("Create"))
				{
					// if (auto info = Platform::SaveFile(AssetSerializer::GetFileFilters()))
					// {
					// 	auto texture = mAsset->CreateSubTexture(mSubTexture);
					// 	AssetManager::GetAssetManager<EditorAssetManager>()->ExportAsset(texture, info.AsString());
					// }
				}
				ImGui::EndChild();
			}

			ImGui::EndTable();
		}
	}
	void TextureEditor::OnSetContext(Ref<Texture2D> asset)
	{
		mSubTexture.Size = {mAsset->GetSize(), 1};
	}
} // namespace BHive
