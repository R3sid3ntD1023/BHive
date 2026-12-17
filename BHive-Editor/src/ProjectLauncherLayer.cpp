#include "ProjectLauncherLayer.h"
#include "EditorLayer.h"
#include "core/Application.h"
#include "core/platform/Platform.h"
#include "core/threading/Threading.h"
#include "gfx/Texture.h"
#include "gfx/imgui/IImGuiProvider.h"
#include "gui/Gui.h"
#include "gui/ImGuiExtended.h"
#include "importers/TextureImporter.h"
#include "inspectors/Inspect.h"
#include "project/Project.h"

namespace BHive
{
	constexpr const char *cSettingsFileName = "Settings.projlncher";

	void ProjectLauncherLayer::OnAttach(Application &app)
	{
		auto &cmd = app.GetSpecification().CommandLine;

		if (std::filesystem::exists(cSettingsFileName))
		{
			std::ifstream in(cSettingsFileName, std::ios::in);
			try
			{
				cereal::BinaryInputArchive ar(in);
				ar(mSettings);
			}
			catch (const std::exception &e)
			{
				LOG_ERROR("{}", e.what())
			}
		}

		for (auto &[name, path] : mSettings.mRecentProjectPaths)
		{
			auto snapshot_path = path.parent_path() / "snapshot.png";
			if (std::filesystem::exists(snapshot_path))
			{
				auto t = TextureImporter::FromFile(snapshot_path);
				mSnapshots[name] = TextureFactory::Create2D(t);
			}
		}
	}

	void ProjectLauncherLayer::OnDetach()
	{

		std::ofstream out(cSettingsFileName, std::ios::out | std::ios::binary);
		try
		{

			cereal::BinaryOutputArchive ar(out);
			ar(mSettings);
			return;
		}
		catch (const std::exception &e)
		{
			LOG_ERROR("{}", e.what())
		}
	}

	void ProjectLauncherLayer::OnGuiRender()
	{
		if (mComplete)
			return;
		static FProjectConfiguration project_configuration{"Untitled", std::filesystem::current_path(), "resources"};
		static bool popup_requested = true;
		if (popup_requested)
		{
			ImGui::OpenPopup("Choose a Project");
			popup_requested = false;
		}

		const auto *viewport = ImGui::GetMainViewport();
		ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
		ImGui::SetNextWindowSize({760.f, 560.f}, ImGuiCond_Appearing);
		if (!ImGui::BeginPopupModal("Choose a Project", nullptr, ImGuiWindowFlags_NoResize))
			return;

		ImGui::TextUnformatted("Create a project or open one of your recent projects.");
		if (ImGui::Button("Create New Project"))
			mCreateProject = true;
		ImGui::SameLine();
		if (ImGui::Button("Open Project..."))
		{
			if (auto path = Platform::OpenFile(Project::GetFileFilter()))
				OpenProject(path);
		}

		ImGui::Separator();
		ImGui::TextUnformatted("Recent Projects");
		const float tile_width = 196.f;
		const float image_height = 112.f;
		const int columns = std::max(1, (int)(ImGui::GetContentRegionAvail().x / tile_width));
		if (ImGui::BeginTable("##recent-projects", columns, ImGuiTableFlags_SizingStretchSame))
		{
			for (auto &[name, path] : mSettings.mRecentProjectPaths)
			{
				ImGui::TableNextColumn();
				ImGui::PushID(path.string().c_str());
				bool clicked = false;
				if (auto snapshot = mSnapshots.find(name); snapshot != mSnapshots.end())
					clicked = ImGui::ImageButton("##thumbnail", (ImTextureID)IImGuiTextureProvider::GetID(*snapshot->second), {tile_width - 12.f, image_height}, {0, 1}, {1, 0});
				else
					clicked = ImGui::Button("No Preview", {tile_width - 12.f, image_height});

				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("%s", path.string().c_str());
				if (clicked)
					OpenProject(path);
				ImGui::SetCursorPosY(ImGui::GetCursorPosY() - image_height - ImGui::GetStyle().ItemSpacing.y);
				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8.f);
				ImGui::TextUnformatted(name.c_str());
				ImGui::PopID();
			}
			ImGui::EndTable();
		}

		if (mCreateProject)
		{
			ImGui::Separator();
			ImGui::TextUnformatted("New Project");
			Inspect::get().inspect("Project Name", project_configuration, project_configuration.Name, false, false);
			Inspect::get().inspect("Project Directory", project_configuration, project_configuration.ProjectDirectory, false, false);
			Inspect::get().inspect("Resource Directory", project_configuration, project_configuration.ResourcesDirectory, false, false);
			if (ImGui::Button("Create##project"))
				CreateProject(project_configuration, mMessage);
			ImGui::SameLine();
			if (ImGui::Button("Cancel##project"))
			{
				mCreateProject = false;
				mMessage.clear();
			}
		}
		if (!mMessage.empty())
			ImGui::TextUnformatted(mMessage.c_str());

		ImGui::EndPopup();
	}

	void ProjectLauncherLayer::OpenProject(const std::filesystem::path &path)
	{
		const auto file_name = path.stem().string();
		mSettings.mRecentProjectPaths[file_name] = path;
		if (!Project::LoadProject(path) || !Project::GetActive())
		{
			mMessage = "Could not open project: " + path.string();
			return;
		}

		OnProjectSelected.invoke();
		ImGui::CloseCurrentPopup();
		mComplete = true;
	}

	void ProjectLauncherLayer::CreateProject(const FProjectConfiguration &config, std::string &message)
	{
		if (config.Name.empty() || config.ProjectDirectory.empty())
		{
			message = "Project name and directory are required";
			return;
		}

		auto path = config.ProjectDirectory / (config.Name + Project::GetExtension());
		if (std::filesystem::exists(path))
		{
			message = "Project Already exists";
			return;
		}

		std::error_code error;
		std::filesystem::create_directories(config.ProjectDirectory, error);
		if (!error)
			std::filesystem::create_directories(config.ProjectDirectory / config.ResourcesDirectory, error);
		if (error)
		{
			message = "Could not create project directory: " + error.message();
			return;
		}

		Project::New(config);
		if (!Project::SaveProject())
		{
			message = "Could not save project";
			return;
		}

		OpenProject(path);
	}

} // namespace BHive
