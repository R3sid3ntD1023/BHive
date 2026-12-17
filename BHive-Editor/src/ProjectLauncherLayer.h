#pragma once

#include "core/Core.h"
#include "core/Layer.h"
#include "core/delegates/EventDelegate.h"

namespace BHive
{
	DECLARE_EVENT(FOnProjectLauncherSelected)
	struct FProjectConfiguration;
	class Texture2D;

	// stores launcher settings
	struct FProjectLauncherSettings
	{
		std::unordered_map<std::string, std::filesystem::path> mRecentProjectPaths;

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP("RecentProjects", mRecentProjectPaths));
		}
	};

	class ProjectLauncherLayer : public Layer
	{
	public:
		static inline FOnProjectLauncherSelectedEvent OnProjectSelected;

	private:
		void OnAttach(Application &app) override;

		void OnDetach() override;

		void OnGuiRender() override;

	private:
		void OpenProject(const std::filesystem::path &path);
		void CreateProject(const FProjectConfiguration &config, std::string &message);

	private:
		FProjectLauncherSettings mSettings;
		std::string mMessage;
		std::unordered_map<std::string, Ref<Texture2D>> mSnapshots;
		bool mCreateProject = false;
		bool mComplete = false;
	};

} // namespace BHive
