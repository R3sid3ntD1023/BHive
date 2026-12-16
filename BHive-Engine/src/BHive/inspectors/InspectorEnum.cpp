#include "InspectorEnum.h"
#include "gui/ImGuiExtended.h"
#include "core/EnumAsByte.h"

namespace BHive
{
	using EnumNames = std::unordered_map<int, std::string>;

	EnumNames GetEnumNameValues(const rttr::enumeration &enumeration)
	{
		static std::unordered_map<std::string, EnumNames> cache;

		auto type = enumeration.get_name().data();
		if (cache.contains(type))
			return cache.at(type);

		for (auto &name : enumeration.get_names())
		{
			auto value = enumeration.name_to_value(name).to_uint8();
			cache[type].emplace(value, name.data());
		}

		return cache[type];
	}

	bool Inspector_Enum::inspect(const rttr::variant &owner, rttr::variant &var, const MetaGetter &GetMetaData, const bool is_read_only)
	{
		auto type = var.get_type();
		auto data = var.to_int();
		auto enumeration = type.get_enumeration();
		auto names = GetEnumNameValues(enumeration);

		if (!names.contains(data))
		{
			ImGui::Text("%d", data);
			return false;
		}

		std::string display_name = names.at(data);

		if (is_read_only)
		{
			ImGui::Text("%s", display_name.c_str());
			return false;
		}

		bool changed = false;
		auto bitflags = type.get_metadata(EPropertyFlags_BitFlags);
		auto as_bits = bitflags ? bitflags.to_bool() : false;

		if (as_bits)
		{
			for (auto &[value, name] : names)
			{
				bool has_flag = (data & value) != 0;
				if (has_flag)
					display_name += "|" + name;
			}
		}

		if (ImGui::BeginCombo("##", display_name.c_str()))
		{
			for (auto &[value, name] : names)
			{

				if (as_bits)
				{
					changed |= ImGui::CheckboxFlags(name.c_str(), &data, value);
				}
				else
				{
					if (ImGui::Selectable(name.c_str(), value == data))
					{
						data = value;
						changed |= true;
					}
				}
			}

			ImGui::EndCombo();
		}

		if (changed)
		{
			rttr::variant arg(data);
			arg.convert(enumeration.get_underlying_type());
			arg.convert(var.get_type());
			var = arg;
		}

		return changed;
	}

	bool Inspector_EnumAsByte::inspect(const rttr::variant &owner, rttr::variant &var, const MetaGetter &GetMetaData, const bool is_read_only)
	{
		auto data = &var.get_value<TEnumAsByteBase>();
		auto enumeration = data->GetEnumeration();
		auto name_value = GetEnumNameValues(enumeration);
		std::string display_name = "";
		auto current_value = data->Get();

		if (is_read_only)
		{
			ImGui::Text("%s", display_name.c_str());
			return false;
		}

		for (auto &[value, name] : name_value)
		{
			bool has_flag = (current_value & value) != 0;
			if (has_flag)
				display_name += name + "|";
		}

		if (display_name.empty())
			display_name = "None";

		bool changed = false;
		if (ImGui::BeginCombo("##", display_name.c_str()))
		{
			for (auto &[value, name] : name_value)
			{
				if (value == 0)
					continue;

				changed |= ImGui::CheckboxFlags(name.c_str(), &current_value, value);
			}

			ImGui::EndCombo();
		}

		if (changed)
		{
			data->Set(current_value);
		}

		return changed;
	}

	REFLECT_INSPECTOR(Inspector_Enum, rttr::enumeration);
	REFLECT_INSPECTOR(Inspector_EnumAsByte, TEnumAsByteBase);

} // namespace BHive