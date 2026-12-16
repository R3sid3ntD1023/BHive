#include "InspectorAsset.h"
#include "asset/AssetManager.h"
#include "asset/EditorAssetManager.h"
#include "gui/ImGuiExtended.h"
#include "gui/PayloadHelpers.h"
#include "project/Project.h"

#define ASSET_DRAG_DROP_NAME "CONTENT_BROWSER_ITEM"

namespace BHive
{
	class Texture2D;

	template <typename T>
	bool Inspector_Asset<T>::inspect(const rttr::variant &owner, rttr::variant &var, const MetaGetter &GetMetaData, const bool is_read_only)
	{

		auto asset_manager = AssetManager::GetAssetManager<EditorAssetManager>();
		if (!asset_manager)
			return false;

		auto data = var.get_value<AssetHandle<T>>();
		const auto type = rttr::type::get<T>();
		auto &metaData = asset_manager->GetMetaData(data.GetID());
		const auto &display_name = metaData ? metaData.Name : "None";

		if (is_read_only)
		{
			ImGui::TextUnformatted(display_name.data());
			return false;
		}

		bool changed = false;
		const auto &registry = asset_manager->GetAssetRegistry();

		if (ImGui::BeginCombo("##", display_name.c_str(), ImGuiComboFlags_PopupAlignLeft))
		{
			if (ImGui::Selectable("None", display_name == "None"))
			{
				data = {NullID};
				changed |= true;
			}

			for (auto &[id, meta] : registry)
			{
				if (!meta.Type.is_derived_from(type))
					continue;

				auto name = meta.Name;

				ImGui::PushID(id);
				auto selected = ImGui::Selectable(name.c_str(), display_name == name);

				if (meta.Type.is_derived_from<Texture2D>())
				{
					ImGui::SameLine();
					auto texture = AssetManager::GetAsset<Texture2D>(id);

					auto lineHeight = ImGui::GetLineHeight();
					ImGui::Image(texture.get(), {lineHeight, lineHeight});
				}

				ImGui::PopID();

				if (selected)
				{
					data = id;
					changed |= true;
					break;
				}
			}

			ImGui::EndCombo();
		}

		if (ImGui::BeginDragDropTarget())
		{
			if (auto payload = ImGui::AcceptDragDropPayload(ASSET_DRAG_DROP_NAME))
			{
				auto buffer = (const char *)payload->Data;
				auto entries = PayloadHelpers::GetEntriesFromBuffer(buffer, payload->DataSize);
				if (!entries.empty())
				{
					auto relative = Project::GetResourceRelativePath(entries[0]);
					auto handle = asset_manager->GetHandle(relative);
					auto &handleMetaData = asset_manager->GetMetaData(handle);
					if (handleMetaData.Type.is_derived_from(type))
					{
						data = handle;
						changed |= true;
					}
				}
			}
			ImGui::EndDragDropTarget();
		}

		if (data)
		{
			if (ImGui::BeginItemTooltip())
			{
				ImGui::TextUnformatted(display_name.c_str());
				ImGui::EndTooltip();
			}
		}

		if (changed)
		{
			var = data;
		}

		return changed;
	}
} // namespace BHive
