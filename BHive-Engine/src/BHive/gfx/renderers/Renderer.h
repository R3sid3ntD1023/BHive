#pragma once

#include "LineRenderer.h"
#include "QuadRenderer.h"
#include "RenderGraphScheduler.h"
#include "ViewSystem.h"
#include "core/Core.h"
#include "gfx/RendererAPI.h"
#include "gfx/registries/IResourceRegistry.h"

namespace BHive
{

	class Texture;
	class VertexArray;
	class BufferBase;

	struct FPendingPass
	{
		std::string Name;
		EPassType Type;
		std::function<void(FPass &)> BuildFunc;
	};

	struct RendererTemplates
	{
	public:
		static const BindingSetTemplate &Global();
		static const BindingSetTemplate &Object();
		static const BindingSetTemplate &Lighting();
		static const BindingSetTemplate &Shadow();
		static const BindingSetTemplate &ImageLighting();
		static const std::vector<BindingSetTemplate> &GetTemplates();
	};

	class BHIVE_API Renderer
	{

	public:
		Renderer(Scope<RendererAPI> api);

		~Renderer();

		struct BHIVE_API Statitics
		{
			uint32_t DrawCalls;
			uint32_t InstanceCount;
		};

		void BeginFrame();

		void Flush();

		void EndFrame();

		void ExecuteGraph(Graph &graph);

		void ResetStats();

		void BeginBatching();

		void EndBatching();

		template <typename Fn>
		void SubmitImmediate(Fn &&fn)
		{
			mScheduler.SubmitImmediate(fn);
		}

		static Renderer &Get() { return *sInstance; }

#pragma region RENDERGRAPH

		Graph &GetActiveGraph();

		FPass &GetActivePass();

		FPass &BeginPass(const std::string &name, EPassType type, const FPassState &state = {});

		void DeferPass(const std::string &name, EPassType type, const FPassState &state = {}, std::function<void(FPass &)> fn = {});

		void EndPass();

		void SetPassConfig(const PassConfig &config);

		const PassConfig &GetPassConfig() { return mPassConfig; };

#pragma endregion

		template <typename T>
			requires(std::is_base_of_v<RendererAPI, T>)
		inline T *GetGraphicsAPI() const
		{
			return Cast<T>(mAPI.get());
		}

		inline RendererAPI *GetGraphicsAPI() const { return mAPI.get(); }

		const Statitics &GetStats() const { return mStats; }

		Ref<Texture2D> GetWhiteTexture() const;

	private:
		Scope<RendererAPI> mAPI;

		// Declared right after mAPI so it runs after every later member (Line, Quad, ...) is destroyed.
		struct APIShutdownGuard
		{
			RendererAPI *API;
			~APIShutdownGuard() { API->Shutdown(); }
		} mAPIShutdownGuard{mAPI.get()};

		Ref<struct RenderData> mData;

		RenderGraphScheduler mScheduler;

		// rendergraph
		Graph mGraph;

		PassConfig mPassConfig;

		bool mFrameActive = false;

		Statitics mStats{};

		static inline Renderer *sInstance = nullptr;

	public:
		LineRenderer Line;

		QuadRenderer Quad;
	};

} // namespace BHive
