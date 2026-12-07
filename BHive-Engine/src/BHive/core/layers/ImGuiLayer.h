#pragma once

#include "core/Layer.h"
#include "gui/GUICore.h"

struct GLFWwindow;
struct ImDrawData;
struct ImGuiContext;

namespace BHive
{
	class Window;
	class Texture;

	/*gui class that uses imgui*/
	class BHIVE_API ImGuiLayer : public Layer
	{
	public:
		virtual ~ImGuiLayer() = default;

		void OnAttach(Application &) override;

		void OnDetach() override;

		void OnEvent(Event &event) override;

		virtual void BeginFrame();

		void EndFrame(glm::vec2 displaySize);

		void SetColorsDark();

		void BlockEvents(bool block);

		ImGuiContext *GetContext() const;

		void GetAllocatorCallbacks(void *alloc_func, void *free_func, void **user_data) const;

		static Ref<ImGuiLayer> Create(GLFWwindow *window);

		virtual void Init();

		virtual void Shutdown();

	protected:
		virtual void OnSubmitRenderData(ImDrawData *drawData) {};

	private:
		bool mBlockEvents{false};
	};
} // namespace BHive