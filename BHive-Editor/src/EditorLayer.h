#pragma once

#include "EditorContentBrowser.h"
#include "asset/EditorAssetManager.h"
#include "core/Command.h"
#include "core/Layer.h"
#include "core/events/ApplicationEvents.h"
#include "core/events/KeyEvents.h"
#include "gfx/cameras/EditorCamera.h"
#include "gfx/renderers/LineRenderer.h"
#include "gfx/cameras/EditorCameraController.h"

namespace BHive
{

	class ImSceneHierarchy;
	class SceneRenderer;
	class World;

	struct FGizmoData
	{
		int32_t Operation = 0;
		int32_t Mode = 0;
		int32_t IsSnappingEnabled{0};
		std::unordered_map<uint8_t, glm::vec3> SnapValues;

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP(Operation), MAKE_NVP(Mode), MAKE_NVP(IsSnappingEnabled), MAKE_NVP(SnapValues));
		}
	};

	struct FWindowLayout
	{
		std::string Name;

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP(Name));
		}
	};

	struct EditorStyles
	{
		FGrid GridStyle;
	};

	class EditorLayer : public Layer
	{
	private:
		Ref<SceneRenderer> mRenderer;
		Ref<World> mEditorWorld;
		Ref<World> mActiveWorld;

		Ref<ImSceneHierarchy> mSceneHeirarchyPanel;
		Ref<EditorContentBrowser<EditorAssetManager>> mContentBrowser;
		EditorCamera mEditorCamera;
		EditorCameraController mCameraController;

		Ref<EditorAssetManager> mAssetManager;

		glm::ivec2 mViewportSize{};
		glm::ivec2 mViewportBounds[2] = {};
		bool mViewportHovered{false}, mViewportFocused{false};
		bool mWaitingForProject{false};

		std::unordered_map<FInputCommand, std::function<void()>> mCommands;

		std::filesystem::path mCurrentWorldPath = "";

		FGizmoData mGizmo;
		FWindowLayout mCurrentLayout{"default.ini"};
		EditorStyles mStyles;

	public:
		void OnAttach(Application &app) override;
		void OnUpdate(float) override;
		void OnRender(Renderer &renderer) override;
		void OnDetach() override;
		void OnEvent(Event &e) override;
		void OnGuiRender() override;
		void SetupDefaultCommands();

		template <typename A>
		void Serialize(A &ar)
		{
			ar(MAKE_NVP("Layout", mCurrentLayout), MAKE_NVP("Camera", mEditorCamera), MAKE_NVP("Gizmo", mGizmo));
		}

	private:
		void InitRenderer(const glm::uvec2 &size);

		bool OnWindowResize(WindowResizeEvent &e);
		bool OnKeyEvent(KeyEvent &e);

		void CreateWorld();
		void SaveWorld();
		void SaveWorldAs();
		void LoadWorld();
		void LoadWorld(const std::filesystem::path &path);
		void SetActiveWorld(const Ref<World> &world);
		bool LoadProjectLibrary(const std::string &lib);

		void OpenProject(const std::filesystem::path &path);
		void OnProjectOpened();
		void LoadEditorConfigFile();
		void SaveEditorConfigFile();

		void ClearSelection();
		void DrawGimzos();

#pragma region GUI
		void ViewportGUI();
		void Viewport();

#pragma endregion
	};

} // namespace BHive
