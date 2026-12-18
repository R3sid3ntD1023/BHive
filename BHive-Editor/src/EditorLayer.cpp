#include "EditorLayer.h"
#include "ProjectLauncherLayer.h"
#include "GUI/Gui.h"
#include "ImGuizmo.h"
#include "contextmenus/ContextMenus.h"
#include "core/Application.h"
#include "core/Window.h"
#include "core/layers/ImGuiLayer.h"
#include "core/math/MathFunctionLibrary.h"
#include "core/math/RayCasting.h"
#include "core/platform/Platform.h"
#include "core/subsystem/SubSystem.h"
#include "dragdropfactories/DragDropFactory.h"
#include "gfx/renderers/Renderer.h"
#include "gfx/imgui/IImGuiProvider.h"
#include "gfx/Texture.h"
#include "gfx/factories/MeshFactory.h"
#include "gfx/material/StandardMaterial.h"
#include "gui/ImGuiExtended.h"
#include "gui/PayloadHelpers.h"
#include "inspectors/Inspect.h"
#include "project/Project.h"
#include "gfx/renderers/SceneRenderer.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"
#include "subsystems/Selection.h"
#include "undoredo/Commands.h"
#include "undoredo/UndoRedo.h"
// windows

#include "windows/AssetWindow.h"
#include "windows/ContentBrowserWindow.h"
#include "windows/HistoryWindow.h"
#include "windows/ImWindowSystem.h"
#include "windows/LogWindow.h"
#include "windows/SceneHeirarchyWindow.h"

#include "core/profiler/CPUGPUProfiler.h"
#include "gfx/textures/ImageUtils.h"
#include "gui/Gimzo.h"
#include "runtime/components/LightComponents.h"

namespace BHive
{
#define RENDER_SETTINGS_POPUP_NAME "RenderSettingsPopup"

	constexpr const char *cImguiLayoutFilter = "Layout (*ini)\0 *.ini\0";

	void EditorLayer::OnAttach(Application &app)
	{
		ProjectLauncherLayer::OnProjectSelected.bind(this, &EditorLayer::OnProjectOpened);
		mWaitingForProject = !Project::GetActive();

		mGizmo.SnapValues[ImGuizmo::TRANSLATE] = glm::vec3{10.f};
		mGizmo.SnapValues[ImGuizmo::ROTATE] = glm::vec3{15.f};
		mGizmo.SnapValues[ImGuizmo::SCALE] = glm::vec3{.25f};

		auto set_world_lamda = [&](const UUID &handle)
		{
			auto asset = AssetManager::GetAsset<World>(handle);

			if (asset)
			{

				mEditorWorld = asset;
				SetActiveWorld(asset);
				mCurrentWorldPath = mAssetManager->GetFilePath(handle);
			}
		};

		FWorldContentMenu::OnAssetOpenedEvent.bind(set_world_lamda);

		auto &window = Application::Get().GetWindow();
		auto &size = window.GetSize();

		InitRenderer(size);

		float aspect = size.x / (float)size.y;
		mEditorCamera = EditorCamera(45.f, aspect, 0.001f, 5000.f);
		AddSubSystem<Selection>();
		auto &icons = AddSubSystem<ThumbnailCache>();
		icons.RegisterIcon("FolderIcon", EDITOR_RESOURCE_PATH "icons/non_empty_folder.png");
		icons.RegisterIcon("FolderIconEmpty", EDITOR_RESOURCE_PATH "icons/empty_folder.png");
		icons.RegisterIcon("Invalid", EDITOR_RESOURCE_PATH "icons/invalid.png");
		icons.RegisterIcon("File", EDITOR_RESOURCE_PATH "icons/FileIcon.png");
		icons.RegisterIcon("PlayIcon", EDITOR_RESOURCE_PATH "icons/PlayIcon.png");
		icons.RegisterIcon("PauseIcon", EDITOR_RESOURCE_PATH "icons/PauseIcon.png");
		icons.RegisterIcon("StepIcon", EDITOR_RESOURCE_PATH "icons/StepIcon.png");
		icons.RegisterIcon("StopIcon", EDITOR_RESOURCE_PATH "icons/StopIcon.png");
		icons.RegisterIcon("PointLight", EDITOR_RESOURCE_PATH "icons/pointlight.png");

		icons.RegisterIcon("Material", EDITOR_RESOURCE_PATH "icons/material.png");
		icons.RegisterIcon("BaseMesh", EDITOR_RESOURCE_PATH "icons/static_mesh.png");
		icons.RegisterIcon("StaticMesh", EDITOR_RESOURCE_PATH "icons/static_mesh.png");
		icons.RegisterIcon("SkeletalMesh", EDITOR_RESOURCE_PATH "icons/skeletal_mesh.png");
		icons.RegisterIcon("Skeleton", EDITOR_RESOURCE_PATH "icons/skeleton.png");
		icons.RegisterIcon("SkeletalAnimation", EDITOR_RESOURCE_PATH "icons/animation.png");
		icons.RegisterIcon("Texture2D", EDITOR_RESOURCE_PATH "icons/texture_2d.png");
		icons.RegisterIcon("TextureCube", EDITOR_RESOURCE_PATH "icons/texture_cube.png");
		icons.RegisterIcon("World", EDITOR_RESOURCE_PATH "icons/world.png");
		icons.RegisterIcon("AnimGraph", EDITOR_RESOURCE_PATH "icons/graph.png");
		icons.RegisterIcon("TerrainAsset", EDITOR_RESOURCE_PATH "icons/world.png");
		icons.RegisterIcon("AudioSource", EDITOR_RESOURCE_PATH "icons/FileIcon.png");
		icons.RegisterIcon("BehaviorTreeAsset", EDITOR_RESOURCE_PATH "icons/graph.png");
		icons.RegisterIcon("Prefab", EDITOR_RESOURCE_PATH "icons/static_mesh.png");
		icons.RegisterIcon("PhysicsMaterial", EDITOR_RESOURCE_PATH "icons/material.png");
		icons.RegisterIcon("InputContext", EDITOR_RESOURCE_PATH "icons/FileIcon.png");
		icons.RegisterIcon("Sprite", EDITOR_RESOURCE_PATH "icons/texture_2d.png");
		icons.RegisterIcon("SpriteSheet", EDITOR_RESOURCE_PATH "icons/texture_2d.png");
		icons.RegisterIcon("FlipBook", EDITOR_RESOURCE_PATH "icons/animation.png");
		AddSubSystem<ImWindowSystem>().ConstructWindow<ImLogWindow>();

		SetupDefaultCommands();
		auto project = Project::GetActive();
		if (project)
		{
			OnProjectOpened();
		}

		if (!mActiveWorld)
		{
			CreateWorld();
		}
	}

	void EditorLayer::OnDetach()
	{
		RemoveSubSystem<ThumbnailCache>();
		RemoveSubSystem<Selection>();
		RemoveSubSystem<ImWindowSystem>();

		ProjectLauncherLayer::OnProjectSelected = {};

		if (Project::GetActive())
			SaveEditorConfigFile();
	}

	void EditorLayer::OnUpdate(float dt)
	{
		if (!mActiveWorld)
			return;

		auto size = mRenderer->GetSize();
		if ((mViewportSize.x > 0.f && mViewportSize.y > 0.f) && (mViewportSize.x != size.x || mViewportSize.y != size.y))
		{
			mEditorCamera.Resize(mViewportSize.x, mViewportSize.y);
			mRenderer->Resize({(uint32_t)mViewportSize.x, (uint32_t)mViewportSize.y});
		}

		if (mViewportHovered)
		{
			mCameraController.Update(dt);
		}

		mActiveWorld->Update(dt);
	}

	void EditorLayer::OnRender(Renderer &renderer)
	{
		if (!mActiveWorld || !mRenderer)
			return;

		mRenderer->Begin(mEditorCamera.GetProjection(), mEditorCamera.GetView());
		mActiveWorld->Render(*mRenderer, renderer);
		renderer.Line.DrawGrid(mStyles.GridStyle);

		auto &thumbnail_cache = GetSubSystem<ThumbnailCache>();
		auto &registry = mActiveWorld->GetRegistry();
		static auto icon = thumbnail_cache.Get("PointLight");
		static FQuadParams params{};
		params.Size = {5, 5};

		auto lambda = [&](const entt::entity &e, const PointLightComponent &component)
		{
			auto gameobject = mActiveWorld->GetGameObject((int32_t)e);
			auto transform = gameobject->GetWorldTransform();
			renderer.Quad.DrawBillboard(mRenderer->GetSceneView().View, params, icon, transform, (int32_t)e);
		};

		registry.view<PointLightComponent>().each(lambda);

		mRenderer->End();
	}

	void EditorLayer::OnEvent(Event &e)
	{
		if (mWaitingForProject)
			return;

		EventDispatcher dispatcher(e);
		dispatcher.Dispatch(this, &EditorLayer::OnWindowResize);
		dispatcher.Dispatch(this, &EditorLayer::OnKeyEvent);
	}

	void EditorLayer::OnGuiRender()
	{
		static std::unordered_map<const char *, bool> windows = {{"ProjectEditor", false}, {"StyleEditor", false}};

		auto &window_system = SubSystemContext::Get().GetSubSystem<ImWindowSystem>();

		GUI::BeginDockSpace("dockspace");

		if (ImGui::BeginMainMenuBar())
		{
			if (ImGui::BeginMenu("File"))
			{
				if (ImGui::MenuItem("New", "Ctrl + N"))
				{
					CreateWorld();
				}

				if (ImGui::MenuItem("Open", "Ctrl + O"))
				{
					LoadWorld();
				}

				if (ImGui::MenuItem("Save", "Ctrl + S"))
				{
					SaveWorld();
				}

				if (ImGui::MenuItem("SaveAs...", "Ctrl + Shift + S"))
				{
					SaveWorldAs();
				}

				if (ImGui::MenuItem("Open Project", "Ctrl + P"))
				{
					if (auto info = Platform::OpenFile(Project::GetFileFilter()))
					{
						OpenProject(info);
					}
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Layouts"))
			{
				if (ImGui::MenuItem("Save Layout"))
				{
					if (auto info = Platform::SaveFile(cImguiLayoutFilter))
					{
						ImGui::SaveIniSettingsToDisk(info.AsString().c_str());
					}
				}

				if (ImGui::MenuItem("Load Layout"))
				{
					if (auto info = Platform::OpenFile(cImguiLayoutFilter))
					{
						ImGui::LoadIniSettingsFromDisk(info.AsString().c_str());
					}
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Windows"))
			{
				if (ImGui::MenuItem("Asset Manager"))
				{
					auto window = window_system.ConstructWindow<ImAssetWindow>();
					window->SetContext(mAssetManager);
				}

				if (ImGui::MenuItem("Profiier"))
				{
					window_system.ConstructWindow<ImProfilerWindow>();
				}

				if (ImGui::MenuItem("History"))
				{
					window_system.ConstructWindow<ImHistoryWindow>();
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Project"))
			{
				if (ImGui::MenuItem("Edit"))
				{
					windows["ProjectEditor"] = true;
				}
				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Renderer"))
			{
				Inspect::get().inspect("Renderer", this, mRenderer);

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Editor Style"))
			{
				windows["StyleEditor"] = true;

				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}

		if (windows["StyleEditor"])
		{
			if (ImGui::Begin("StyleEditor", &windows["StyleEditor"]))
			{
				ImGui::SeparatorText("Grid");

				Inspect::get().inspect("Color", this, mStyles.GridStyle.color);
				Inspect::get().inspect("StepColor", this, mStyles.GridStyle.stepcolor);
				Inspect::get().inspect("Divisions", this, mStyles.GridStyle.divisions);
				Inspect::get().inspect("size", this, mStyles.GridStyle.size);

				ImGui::ShowStyleEditor();
			}

			ImGui::End();
		}

		if (windows["ProjectEditor"])
		{
			if (ImGui::Begin("ProjectEditor", &windows["ProjectEditor"], ImGuiWindowFlags_NoSavedSettings))
			{
				auto &config = Project::GetConfiguration();

				auto scene = AssetManager::GetAsset<World>(config.StartScene);
				if (Inspect::get().inspect("Start Scene", config, scene))
				{
					config.StartScene = scene->GetHandle();
					Project::SaveProject();
				}
			}

			ImGui::End();
		}

#if 0
		if (ImGui::Begin("PostProcesses", nullptr, ImGuiWindowFlags_NoSavedSettings))
		{
			auto &post_proccesses = mRenderer->GetPostProcessPasses();

			for (auto &process : post_proccesses)
			{
				bool enabled = process->IsEnabled();

				if (ImGui::Checkbox(process->GetName(), &enabled))
				{
					process->SetEnabled(enabled);
				}
			}
		}

		ImGui::End();

#endif
		Viewport();

		window_system.Update();

		GUI::EndDockSpace();
	}

	void EditorLayer::SetupDefaultCommands()
	{
		mCommands.emplace(FInputCommand{Key::Q}, [&]() { mGizmo.Operation = 0; });
		mCommands.emplace(FInputCommand{Key::W}, [&]() { mGizmo.Operation = ImGuizmo::TRANSLATE; });
		mCommands.emplace(FInputCommand{Key::E}, [&]() { mGizmo.Operation = ImGuizmo::ROTATE; });
		mCommands.emplace(FInputCommand{Key::R}, [&]() { mGizmo.Operation = ImGuizmo::SCALE; });
		mCommands.emplace(FInputCommand{Key::T}, [&]() { mGizmo.Operation = ImGuizmo::UNIVERSAL; });
		mCommands.emplace(FInputCommand{Key::B}, [&]() { mGizmo.Operation = ImGuizmo::BOUNDS; });
		mCommands.emplace(FInputCommand{Key::L}, [&]() { mGizmo.Mode = ImGuizmo::LOCAL; });
		mCommands.emplace(FInputCommand{Key::K}, [&]() { mGizmo.Mode = ImGuizmo::WORLD; });

		mCommands.emplace(FInputCommand{Key::O, Mod::Control}, [&]() { LoadWorld(); });
		mCommands.emplace(FInputCommand{Key::N, Mod::Control}, [&]() { CreateWorld(); });
		mCommands.emplace(FInputCommand{Key::S, Mod::Control}, [&]() { SaveWorld(); });
		mCommands.emplace(FInputCommand{Key::S, Mod::Control_Shift}, [&]() { SaveWorldAs(); });
		mCommands.emplace(FInputCommand{Key::Z, Mod::Control}, []() { GetSubSystem<UndoRedo>().Undo(); });
		mCommands.emplace(FInputCommand{Key::Y, Mod::Control}, []() { GetSubSystem<UndoRedo>().Redo(); });
		mCommands.emplace(
			FInputCommand{Key::F},
			[&]()
			{
				auto selection = GetSubSystem<Selection>().GetSelection();
				if (selection)
				{
					mEditorCamera.Focus(selection->GetWorldTransform().Translation, selection->GetBounds().Max);
				}
			}
		);
	}

	void EditorLayer::InitRenderer(const glm::uvec2 &size)
	{
		mRenderer = CreateRef<SceneRenderer>();
		mRenderer->Init(size);
	}

	bool EditorLayer::OnWindowResize(WindowResizeEvent &e)
	{

		return false;
	}

	bool EditorLayer::OnKeyEvent(KeyEvent &e)
	{
		if (mViewportHovered || mViewportFocused)
		{
			if (e.Action == EventStatus::PRESS)
			{
				FInputCommand command_code = {e.Key, e.Mods};
				if (mCommands.contains(command_code))
				{
					auto &command = mCommands.at(command_code);
					command();

					return true;
				}
			}
		}
		return false;
	}

	void EditorLayer::ClearSelection()
	{
		SubSystemContext::Get().GetSubSystem<Selection>().Clear();
	}

	void EditorLayer::DrawGimzos()
	{
		auto &selection = SubSystemContext::Get().GetSubSystem<Selection>();
		auto selected_object = selection.GetSelection();

		GizmoContext::SetOrthographic(mEditorCamera.GetProjectionType() != EProjectionType::Perspective);
		GizmoContext::SetRect(mViewportBounds[0].x, mViewportBounds[0].y, mViewportBounds[1].x - mViewportBounds[0].x, mViewportBounds[1].y - mViewportBounds[0].y);

		glm::mat4 view = mEditorCamera.GetView();
		const glm::mat4 projection = mEditorCamera.GetProjection();

		if (selected_object && mGizmo.Operation != -1 && !mActiveWorld->IsRunning())
		{

			Gizmo gizmo{};
			gizmo.SetOperationAndMode(mGizmo.Operation, mGizmo.Mode);

			glm::mat4 world_transform = selected_object->GetWorldTransform().ToMat4();

			auto snap_value = mGizmo.IsSnappingEnabled ? mGizmo.SnapValues[(ImGuizmo::OPERATION)mGizmo.Operation] : glm::vec3{0.0f};

			glm::mat4 delta{1.0f};

			gizmo.Manipulate(view, projection, world_transform, delta, snap_value);

			if (gizmo)
			{
				glm::mat4 local_transform = delta * selected_object->GetLocalTransform().ToMat4();
				selected_object->SetLocalTransform(FTransform().FromMat(local_transform));
			}
		}

		auto view_size = 100.0f;
		auto view_position = ImVec2(mViewportBounds[1].x - view_size, mViewportBounds[0].y);
		ViewGizmo view_gizmo{};
		view_gizmo.ViewManipulate(view, mEditorCamera.GetDistance(), view_position, {view_size, view_size}, 0x00000000);

		if (view_gizmo)
		{
			mEditorCamera.SetView(view);
		}
	}

	void EditorLayer::CreateWorld()
	{
		SubSystemContext::Get().GetSubSystem<Selection>().Clear();

		mEditorWorld = CreateRef<World>();
		SetActiveWorld(mEditorWorld);

		mCurrentWorldPath = "";
		auto &window = Application::Get().GetWindow();
		window.SetTitle("New World");
	}

	void EditorLayer::SaveWorld()
	{
		if (mCurrentWorldPath.empty())
		{
			SaveWorldAs();
			return;
		}

		AssetSerializer::Export(mEditorWorld, mCurrentWorldPath);

		auto &window = Application::Get().GetWindow();
		window.SetTitle(mCurrentWorldPath.stem().string());

		auto path = Project::GetProjectDirectory() / "snapshot.png";
		if (auto output = Cast<Texture2D>(mRenderer->GetOutput().get()))
			ImageUtils::SaveImage(path, output);
	}

	void EditorLayer::SaveWorldAs()
	{
		if (auto info = Platform::SaveFile(AssetSerializer::GetFileFilters()))
		{
			AssetSerializer::Export(mEditorWorld, info);
			mCurrentWorldPath = info;
			mAssetManager->ImportAsset(mCurrentWorldPath);
		}
	}

	void EditorLayer::LoadWorld()
	{
		if (auto info = Platform::OpenFile(AssetSerializer::GetFileFilters()))
		{
			LoadWorld(info);
		}
	}

	void EditorLayer::LoadWorld(const std::filesystem::path &path)
	{
		auto loaded_asset = AssetSerializer::Import(path, rttr::type::get<World>());
		auto loaded_world = Cast<World>(loaded_asset);
		if (!loaded_world)
			return;

		mEditorWorld = loaded_world;
		SetActiveWorld(mEditorWorld);
		mCurrentWorldPath = path;
	}

	void EditorLayer::SetActiveWorld(const Ref<World> &world)
	{
		if (!world)
			return;

		ClearSelection();

		mActiveWorld = world;
		if (mSceneHeirarchyPanel)
			mSceneHeirarchyPanel->SetContext(mActiveWorld);
	}

	bool EditorLayer::LoadProjectLibrary(const std::string &lib)
	{
		rttr::library project_lib(lib);
		if (project_lib.is_loaded())
			project_lib.unload();

		if (!project_lib.load())
		{
			LOG_ERROR("RTTR::ERROR - Library {}", project_lib.get_error_string());
			return false;
		}

		LOG_INFO("Plugin Library {} loaded", lib);
		return true;
	}

	void EditorLayer::OpenProject(const std::filesystem::path &path)
	{
		auto proj = Project::LoadProject(path);
		OnProjectOpened();
	}

	void EditorLayer::OnProjectOpened()
	{
		if (!Project::GetActive())
			return;
		mWaitingForProject = false;

		auto &window_system = GetSubSystem<ImWindowSystem>();
		auto project_name = Project::GetProjectName();
		const auto resource_directory = Project::GetResourceDirectory();
		const auto module_path = Project::GetModulePath();

		mContentBrowser = window_system.ConstructWindow<EditorContentBrowser<EditorAssetManager>>(resource_directory);
		mSceneHeirarchyPanel = window_system.ConstructWindow<ImSceneHierarchy>();
		mContentBrowser->SetBaseDirectory(resource_directory);
		mAssetManager = CreateRef<EditorAssetManager>(resource_directory);
		AssetManager::SetAssetManager(mAssetManager.get());

		// DinoIsland's runtime supplies these in-memory assets before loading its world.
		if (project_name == "DinoIsland")
		{
			mAssetManager->RegisterAsset(CreateSphere(1.f), "Sphere", UUID("00000000-0000-0000-0000-000000000001"));
			mAssetManager->RegisterAsset(CreateRef<StandardMaterial>(), "StandardMaterial", UUID("00000000-0000-0000-0000-000000000002"));
			mAssetManager->RegisterAsset(CreatePlane(2000, 2000, 200), "Plane", UUID("00000000-0000-0000-0000-000000000003"));
		}

		if (!LoadProjectLibrary(module_path.string()))
			return;

		// reload content browser directory

		const auto &config = Project::GetConfiguration();
		if (config.StartScene)
		{
			auto path = mAssetManager->GetFilePath(config.StartScene);
			LoadWorld(path);
		}

		LoadEditorConfigFile();
	}

	void EditorLayer::LoadEditorConfigFile()
	{
		if (!Project::GetActive())
			return;
		auto config = Project::GetProjectDirectory() / "EditorConfig.json";
		if (std::filesystem::exists(config))
		{
			std::ifstream in(config, std::ios::in);
			cereal::JSONInputArchive ar(in);
			ar(*this);
		}

		auto layout = std::filesystem::path(EDITOR_RESOURCE_PATH) / ("layouts/" + mCurrentLayout.Name);
		ImGui::LoadIniSettingsFromDisk(layout.string().c_str());
	}

	void EditorLayer::SaveEditorConfigFile()
	{
		if (!Project::GetActive())
			return;
		auto config = Project::GetProjectDirectory() / "EditorConfig.json";
		std::ofstream out(config, std::ios::out);
		cereal::JSONOutputArchive ar(out);
		ar(*this);
	}

	void EditorLayer::Viewport()
	{
		static bool viewport_status = true;

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});

		if (ImGui::Begin("Viewport", &viewport_status))
		{

			bool shown = ImGui::BeginChild("Viewport##Image", {}, 0, ImGuiWindowFlags_MenuBar);

			if (shown)
			{
				// menu bar
				ViewportGUI();

				auto size = ImGui::GetContentRegionAvail();
				auto viewport_min_region = ImGui::GetWindowContentRegionMin();
				auto viewport_max_region = ImGui::GetWindowContentRegionMax();
				auto viewport_offset = ImGui::GetWindowPos();
				mViewportHovered = ImGui::IsWindowHovered();
				mViewportFocused = ImGui::IsWindowFocused();
				Application::Get().GetImGuiLayer()->BlockEvents(!(mViewportHovered && mViewportFocused));

				mViewportSize = {size.x, size.y};
				mViewportBounds[0] = {viewport_min_region.x + viewport_offset.x, viewport_min_region.y + viewport_offset.y};
				mViewportBounds[1] = {viewport_max_region.x + viewport_offset.x, viewport_max_region.y + viewport_offset.y};

				auto output = mRenderer->GetOutput();
				if (output)
					ImGui::Image((ImTextureID)IImGuiTextureProvider::GetID(*output), size, {0, 1}, {1, 0});

				DrawGimzos();

				if (mViewportFocused || mViewportHovered)
				{

					if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsMouseReleased(ImGuiMouseButton_Left) && !GizmoContext::IsUsing())
					{
						auto [mx, my] = ImGui::GetMousePos();
						mx -= mViewportBounds[0].x;
						my -= mViewportBounds[0].y;
						my = mViewportSize.y - my;
						int mouse_x = (int)mx;
						int mouse_y = (int)my;

						// mRenderer->Pick({mouse_x, mouse_y});
					}
				}

				if (ImGui::BeginDragDropTarget())
				{
					if (auto payload = ImGui::AcceptDragDropPayload(DRAG_DROP_SOURCE_TYPE))
					{
						auto data = (const char *)payload->Data;
						auto entries = PayloadHelpers::GetEntriesFromBuffer(data, payload->DataSize);

						for (auto &entry : entries)
						{
							const auto &camera_view = mEditorCamera.GetView();
							const auto mouse_pos = ImGui::GetMousePos();
							auto mouse_ray
								= MathFunctionLibrary::GetMouseRay(mouse_pos.x, mouse_pos.y, mViewportSize.x, mViewportSize.y, mEditorCamera.GetProjection(), camera_view);

							glm::vec3 cameraPos = camera_view[0].xyz;
							float distance = glm::distance(cameraPos, {0, 0, 0});
							auto point = RayCast::GetPointOnRay(cameraPos, mouse_ray, distance);

							auto relative = std::filesystem::relative(entry, Project::GetResourceDirectory());
							auto metadata = mAssetManager->GetMetaData(relative);

							if (metadata)
							{

								if (auto asset = mAssetManager->GetAsset(metadata.Handle))
								{
									if (auto factory = DragDropFactory::GetFactoryFromType(metadata.Type); factory && factory->CanCreate(metadata.Type))
										factory->CreateFrom(asset, metadata.Name, mActiveWorld.get(), {point});
								}
							}
						}
					}

					ImGui::EndDragDropTarget();
				}

				ImGui::EndChild();
			}
		}

		ImGui::End();
		ImGui::PopStyleVar();
	}

	void EditorLayer::ViewportGUI()
	{
		auto &thumbnail_cache = GetSubSystem<ThumbnailCache>();

		// icons
		auto play_icon = thumbnail_cache.Get("PlayIcon");
		auto stop_icon = thumbnail_cache.Get("StopIcon");
		auto pause = thumbnail_cache.Get("PauseIcon");
		auto step = thumbnail_cache.Get("StepIcon");

		const bool running = mActiveWorld->IsRunning();
		const bool paused = mActiveWorld->IsPaused();
		auto icon = running ? stop_icon : play_icon;
		auto pause_icon = !paused ? pause : play_icon;
		const auto icon_size = ImGui::GetLineHeight() * .75f;
		auto spacing = ImGui::GetStyle().ItemSpacing.x;
		const int num_buttons = 3;

		bool opened = ImGui::BeginMenuBar();

		if (opened)
		{
			auto width = ImGui::GetContentRegionAvail().x;

			if (ImGui::Button("Add New"))
			{
				ImGui::OpenPopup("ADD_NEW_GAMEOBJECT_MENU");
			}

			if (ImGui::BeginPopup("ADD_NEW_GAMEOBJECT_MENU"))
			{
				ImGui::EndPopup();
			}

			ImGui::RadioButton("Local", &mGizmo.Mode, ImGuizmo::LOCAL);
			ImGui::RadioButton("World", &mGizmo.Mode, ImGuizmo::WORLD);

			ImGui::SetCursorPosX((width * .5f) - (3 * icon_size + spacing * 3.f));
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.f);

			if (ImGui::ImageButton("Viewport##PlayIcon", (ImTextureID)IImGuiTextureProvider::GetID(*icon), {icon_size}, {0, 1}, {1, 0}))
			{
				SubSystemContext::Get().GetSubSystem<Selection>().Clear();
				if (running)
				{

					mActiveWorld->End();
					mActiveWorld = mEditorWorld;
					mSceneHeirarchyPanel->SetContext(mActiveWorld);
				}
				else
				{
					mActiveWorld = mEditorWorld->Copy();
					mSceneHeirarchyPanel->SetContext(mActiveWorld);
					mActiveWorld->Begin();
				}
			}

			ImGui::SameLine();

			ImGui::BeginDisabled(!running);
			if (ImGui::ImageButton("Viewport##PauseIcon", (ImTextureID)IImGuiTextureProvider::GetID(*pause_icon), {icon_size}, {0, 1}, {1, 0}))
			{
				mActiveWorld->SetPaused(!paused);
			}

			ImGui::SameLine();

			if (ImGui::ImageButton("Viewport##StepIcon", (ImTextureID)IImGuiTextureProvider::GetID(*step), {icon_size}, {0, 1}, {1, 0}))
			{
				mActiveWorld->Step();
			}

			ImGui::EndDisabled();
			ImGui::PopStyleVar();
		}

		ImGui::EndMenuBar();
	}

} // namespace BHive
