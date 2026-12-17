#include "AssetEditor.h"
#include "core/platform/Platform.h"
#include "asset/AssetSerializer.h"

namespace BHive
{
	AssetEditor::AssetEditor(int flags)
		: ImWindowBase(ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_HorizontalScrollbar | flags)
	{
	}

	void AssetEditor::OnMenuBar()
	{
		if (ImGui::BeginMenu("File"))
		{
			if (ImGui::MenuItem("Save", "Ctrl + S"))
			{
				Save();
			}

			if (ImGui::MenuItem("SaveAs", "Ctrl +Alt + S"))
			{
				SaveAs();
			}

			ImGui::EndMenu();
		}

		if (IsFocused())
		{
			if (ImGui::IsKeyPressed(ImGuiKey_S))
			{
				if (ImGui::IsKeyDown(ImGuiMod_Ctrl))
				{

					if (ImGui::IsKeyDown(ImGuiMod_Alt))
					{
						SaveAs();
					}
					else
					{
						Save();
					}
				}
			}
		}
	}

	void AssetEditor::SaveAs()
	{
		if (auto info = Platform::SaveFile(".asset\0(*.asset)\0"))
		{
			mCurrentSavePath = info;
			Save();
		}
	}

	void AssetEditor::Save()
	{
		OnSave(mCurrentSavePath);
		LOG_TRACE("Saved Asset {} at", mCurrentSavePath);
	}

} // namespace BHive
