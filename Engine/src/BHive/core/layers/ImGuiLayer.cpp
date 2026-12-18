#include "core/Application.h"
#include "core/events/Event.h"
#include "core/Window.h"
#include "ImGuiLayer.h"
#include <glfw/glfw3.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <imgui.h>
#include <implot.h>

#ifdef IMGUI_SHARED
	#undef IMGUI_SHARED
	#define IMGUI_API
#endif

#include <ImGuizmo.h>

namespace BHive
{
	ImGuiLayer::ImGuiLayer(GLFWwindow *window)
		: mWindow(window)
	{
	}

	void ImGuiLayer::OnAttach()
	{
		Init();
	}

	void ImGuiLayer::OnDetach()
	{
		Shutdown();
	}

	void ImGuiLayer::OnEvent(Event &event)
	{
		if (mBlockEvents)
		{
			auto &io = ImGui::GetIO();

			event.mHandled |= event.IsInCategory(EventCategoryMouse) & io.WantCaptureMouse;
			event.mHandled |= event.IsInCategory(EventCategoryKeyboard) & io.WantCaptureKeyboard;
		}
	}

	void ImGuiLayer::Init()
	{
		IMGUI_CHECKVERSION();
		auto ctx = ImGui::CreateContext();
		auto implot_ctx = ImPlot::CreateContext();

		ImGui::SetCurrentContext(ctx);
		ImPlot::SetCurrentContext(implot_ctx);

		ImGuiIO &io = ImGui::GetIO();
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
		// io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // IF using Docking Branch
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

		ImGuiStyle &style = ImGui::GetStyle();
		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			style.WindowRounding = 0.0f;
			style.Colors[ImGuiCol_WindowBg].w = 1.0f;
		}

		float font_size = 14.f;
		io.Fonts->AddFontFromFileTTF(ENGINE_PATH "/data/fonts/Roboto/Roboto-Bold.ttf", font_size);
		io.FontDefault = io.Fonts->AddFontFromFileTTF(ENGINE_PATH "/data/fonts/Roboto/Roboto-Regular.ttf", font_size);

		SetColorsDark();

		// Setup Platform/Renderer backends
		ImGui_ImplGlfw_InitForOpenGL(mWindow, true); // Second param install_callback=true will install GLFW callbacks and
													 // chain to existing ones.
		ImGui_ImplOpenGL3_Init();
	}

	void ImGuiLayer::Shutdown()
	{
		ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();

		ImPlot::DestroyContext();
		ImGui::DestroyContext();
	}

	void ImGuiLayer::BeginFrame()
	{
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		ImGuizmo::BeginFrame();
	}

	void ImGuiLayer::EndFrame()
	{
		auto &window = Application::Get().GetWindow();
		auto size = window.GetSize();

		ImGuiIO &io = ImGui::GetIO();
		io.DisplaySize = {(float)size.x, (float)size.y};

		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			GLFWwindow *backup_current_context = glfwGetCurrentContext();
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
			if (backup_current_context != glfwGetCurrentContext())
				glfwMakeContextCurrent(backup_current_context);
		}
	}

	void ImGuiLayer::SetColorsDark()
	{
		auto &style = ImGui::GetStyle();
		auto &colors = style.Colors;

		const ImVec4 accent{0.86f, 0.43f, 0.12f, 1.0f};
		const ImVec4 accent_hovered{0.98f, 0.55f, 0.18f, 1.0f};
		const ImVec4 surface{0.105f, 0.108f, 0.112f, 1.0f};
		const ImVec4 surface_hovered{0.17f, 0.175f, 0.18f, 1.0f};
		const ImVec4 surface_active{0.22f, 0.225f, 0.23f, 1.0f};

		style.WindowRounding = 0.0f;
		style.ChildRounding = 2.0f;
		style.FrameRounding = 2.0f;
		style.PopupRounding = 2.0f;
		style.ScrollbarRounding = 2.0f;
		style.GrabRounding = 2.0f;
		style.TabRounding = 2.0f;
		style.WindowBorderSize = 1.0f;
		style.FrameBorderSize = 0.0f;
		style.ItemSpacing = {8.0f, 6.0f};
		style.FramePadding = {6.0f, 4.0f};

		colors[ImGuiCol_Text] = ImVec4{0.88f, 0.88f, 0.88f, 1.0f};
		colors[ImGuiCol_TextDisabled] = ImVec4{0.48f, 0.49f, 0.50f, 1.0f};
		colors[ImGuiCol_WindowBg] = ImVec4{0.075f, 0.078f, 0.082f, 1.0f};
		colors[ImGuiCol_ChildBg] = ImVec4{0.062f, 0.064f, 0.068f, 1.0f};
		colors[ImGuiCol_PopupBg] = ImVec4{0.09f, 0.092f, 0.096f, 0.98f};
		colors[ImGuiCol_Border] = ImVec4{0.19f, 0.195f, 0.20f, 0.75f};
		colors[ImGuiCol_BorderShadow] = ImVec4{0.0f, 0.0f, 0.0f, 0.0f};
		colors[ImGuiCol_FrameBg] = surface;
		colors[ImGuiCol_FrameBgHovered] = surface_hovered;
		colors[ImGuiCol_FrameBgActive] = surface_active;
		colors[ImGuiCol_TitleBg] = ImVec4{0.065f, 0.068f, 0.072f, 1.0f};
		colors[ImGuiCol_TitleBgActive] = ImVec4{0.095f, 0.098f, 0.102f, 1.0f};
		colors[ImGuiCol_TitleBgCollapsed] = ImVec4{0.065f, 0.068f, 0.072f, 1.0f};
		colors[ImGuiCol_MenuBarBg] = ImVec4{0.09f, 0.092f, 0.096f, 1.0f};
		colors[ImGuiCol_ScrollbarBg] = ImVec4{0.045f, 0.047f, 0.05f, 1.0f};
		colors[ImGuiCol_ScrollbarGrab] = ImVec4{0.19f, 0.195f, 0.20f, 1.0f};
		colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4{0.28f, 0.285f, 0.29f, 1.0f};
		colors[ImGuiCol_ScrollbarGrabActive] = ImVec4{0.36f, 0.365f, 0.37f, 1.0f};
		colors[ImGuiCol_CheckMark] = accent_hovered;
		colors[ImGuiCol_SliderGrab] = accent;
		colors[ImGuiCol_SliderGrabActive] = accent_hovered;
		colors[ImGuiCol_Button] = surface;
		colors[ImGuiCol_ButtonHovered] = surface_hovered;
		colors[ImGuiCol_ButtonActive] = surface_active;
		colors[ImGuiCol_Header] = ImVec4{0.13f, 0.135f, 0.14f, 1.0f};
		colors[ImGuiCol_HeaderHovered] = surface_hovered;
		colors[ImGuiCol_HeaderActive] = surface_active;
		colors[ImGuiCol_Separator] = ImVec4{0.20f, 0.205f, 0.21f, 1.0f};
		colors[ImGuiCol_SeparatorHovered] = accent;
		colors[ImGuiCol_SeparatorActive] = accent_hovered;
		colors[ImGuiCol_ResizeGrip] = ImVec4{accent.x, accent.y, accent.z, 0.25f};
		colors[ImGuiCol_ResizeGripHovered] = ImVec4{accent_hovered.x, accent_hovered.y, accent_hovered.z, 0.67f};
		colors[ImGuiCol_ResizeGripActive] = accent_hovered;
		colors[ImGuiCol_Tab] = ImVec4{0.08f, 0.082f, 0.086f, 1.0f};
		colors[ImGuiCol_TabHovered] = surface_hovered;
		colors[ImGuiCol_TabActive] = ImVec4{0.15f, 0.153f, 0.158f, 1.0f};
		colors[ImGuiCol_TabUnfocused] = ImVec4{0.065f, 0.068f, 0.072f, 1.0f};
		colors[ImGuiCol_TabUnfocusedActive] = ImVec4{0.11f, 0.113f, 0.118f, 1.0f};
		colors[ImGuiCol_NavHighlight] = accent_hovered;
		colors[ImGuiCol_TextSelectedBg] = ImVec4{accent.x, accent.y, accent.z, 0.35f};
	}

	void ImGuiLayer::BlockEvents(bool block)
	{
		mBlockEvents = block;
	}

	void *ImGuiLayer::GetContext() const
	{
		return ImGui::GetCurrentContext();
	}

	void ImGuiLayer::GetAllocatorCallbacks(void *alloc_func, void *free_func, void **user_data) const
	{
		ImGui::GetAllocatorFunctions((ImGuiMemAllocFunc *)alloc_func, (ImGuiMemFreeFunc *)free_func, user_data);
	}
} // namespace BHive