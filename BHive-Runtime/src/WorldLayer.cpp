#include "WorldLayer.h"
#include "asset/FactoryRegistry.h"
#include "audio/AudioImporter.h"
#include "audio/AudioSource.h"
#include "core/FPSCounter.h"
#include "core/platform/Platform.h"
#include "gfx/Texture.h"
#include "gfx/factories/FontFactory.h"
#include "gfx/material/Materials.h"
#include "gfx/renderers/SceneRenderer.h"
#include "importers/TextureImporter.h"
#include "runtime/Components.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"
#include "gui/ImGuiExtended.h"
#include "gfx/material/TerrainMaterial.h"
#include "gfx/material/OceanMaterial.h"

#include "gfx/renderers/postprocess/AcesMaterial.h"
#include "gfx/renderers/postprocess/BloomMaterial.h"
#include "gfx/renderers/postprocess/ColorGradingMaterial.h"

#include <Inspect.h>

namespace BHive
{

	void WorldLayer::OnAttach(Application &app)
	{
		const auto &window = app.GetWindow();
		const auto &size = window.GetSize();
		const auto &aspect = window.GetAspectRatio();

		CameraSensitivity sensitivity{};
		sensitivity.ZoomSpeed = EngineConfig::ZoomSpeed;
		sensitivity.PanSpeed = EngineConfig::PanSpeed;
		sensitivity.MoveSpeed = EngineConfig::MoveSpeed;
		sensitivity.OrbitSpeed = EngineConfig::OrbitSpeed;

		mCamera = EditorCamera(75.0f, aspect, 0.1f, 5000.0f);
		mCamera.SetStartState({0, 10, 10}, -90.f, -35.0f);
		mCamera.SetSensitivity(sensitivity);

		mCameraController.SetCamera(&mCamera);

		mRenderer = CreateRef<SceneRenderer>();
		mRenderer->Init(size);

		auto decodedEnviroment = TextureImporter::FromFile(ENGINE_PATH "/data/hdr/kloofendal_43d_clear_puresky_1k.hdr");
		mRenderer->SetEnvironmentTexture(CreateRef<Texture2D>(decodedEnviroment.Size, decodedEnviroment.CreateInfo, decodedEnviroment.Data));
		mRenderer->AddPostProcessMaterial<BloomMaterial>();
		mRenderer->AddPostProcessMaterial<AcesMaterial>();
		mRenderer->AddPostProcessMaterial<ColorGradingMaterial>();

		mCurrentWorld = CreateRef<World>();

		mSceneOutput = CreateRef<Material>("Scene.glsl");
		mSceneOutputPipeline = PipelineFactory::Create(Pipeline::GetDefaultGraphicsPipelineState());

		mFont = FontFactory::Create(ENGINE_PATH "/data/fonts/Roboto/Roboto-Regular.ttf", 16.f);

		AssetManager::SetAssetManager(&mAssetManager);

		auto handle = mAssetManager.ImportAsset("E://Files//Mods//Resident Evil 4  - The Mercenaries - Leon Theme.wav");
		auto texture = mAssetManager.ImportAsset("C:\\Users\\dariu\\Documents\\BHive\\projects\\Mario\\resources\\NES - Super Mario Bros - Tileset.png");

		auto decompressedEnv = TextureImporter::FromFile(ENGINE_PATH "/data/hdr/kloofendal_43d_clear_puresky_1k.hdr");
		auto env = CreateRef<Texture2D>(decompressedEnv.Size, decompressedEnv.CreateInfo, decompressedEnv.Data);
		mRenderer->SetEnvironmentTexture(env);

		mMesh = MeshFactory::CreateSphere(1.f);
		mMaterial = CreateRef<StandardMaterial>();
		auto materialID = mAssetManager.RegisterAsset(mMaterial, "StandardMaterial");

		auto meshID = mAssetManager.RegisterAsset(mMesh, "CubeMesh");

		if (handle)
		{
			auto audio = AssetHandle<AudioSource>(handle);

			auto gameObject = mCurrentWorld->CreateGameObject("AudioGameObj");
			gameObject->AddComponent<PhysicsComponent>();
			gameObject->AddComponent<SphereColliderComponent>();
			gameObject->GetComponent<TransformComponent>()->SetTransform({{0.f, 1.f, 0.f}});
			mAudioComponent = gameObject->AddComponent<AudioComponent>();
			mAudioComponent->AutoPlay = false;
			mAudioComponent->Audio = audio;

			auto sprite = CreateRef<Sprite>(texture, glm::vec2{0, 0}, glm::vec2{1, 1});
			auto s = mAssetManager.RegisterAsset(sprite, "Sprite");

			auto sc = gameObject->AddComponent<SpriteComponent>();
			sc->Sprite = s;
		}

		{
			auto gameObject = mCurrentWorld->CreateGameObject("GameObject2");
			auto p = gameObject->AddComponent<PhysicsComponent>();
			p->Settings.BodyType = EBodyType::Dynamic;
			p->Settings.InitialVelocity = {1.f, 0.f, 0.f};
			gameObject->AddComponent<SphereColliderComponent>();
			gameObject->GetComponent<TransformComponent>()->SetTransform({{0.f, 200.f, 0.f}});

			auto smp = gameObject->AddComponent<StaticMeshComponent>();
			smp->SetStaticMesh(meshID);
			smp->SetMaterial(0, materialID);
		}

		{
			Ref<TerrainAsset> asset = CreateRef<TerrainAsset>();
			asset->Parameters.Resolution = 512;
			asset->Parameters.WorldHalfSize = 1000;
			asset->Parameters.Scale = 50.0f;

			TerrainImporter::Import(*asset, "C:\\Users\\dariu\\Documents\\Game\\assets\\textures\\hawaii_height_map.png");

			auto terrainMaterial = CreateRef<TerrainMaterial>();
			auto terrainID = mAssetManager.RegisterAsset(terrainMaterial, "Terrain");
			auto terrain = mCurrentWorld->CreateGameObject("Terrain");
			terrain->AddComponent<PhysicsComponent>();
			auto comp = terrain->AddComponent<TerrainComponent>();
			comp->TerrainAsset = asset;
			comp->SetMaterial(terrainID);
			comp->Build();
			auto &t = comp->GetTerrain();

			FShoreParameters shoreParameters{};
			shoreParameters.Extent = 1600;
			t.GenerateShoreMap(shoreParameters);
			auto shoreMap = t.GetShoreMap();

			auto oceanMat = CreateRef<OceanMaterial>();
			oceanMat->SetFlags(EMaterialFlags::DoubleSided);
			oceanMat->SetSurfaceType(Material::ESurfaceType::Transparent);
			oceanMat->SetTexture("ShoreMap", {shoreMap});
			oceanMat->SetParam("ShoreCenter", shoreParameters.Center);
			oceanMat->SetParam("ShoreExtent", shoreParameters.Extent);
			oceanMat->SetParam("WindDirection", glm::vec2(1, 0));

			auto ocean = mCurrentWorld->CreateGameObject("Ocean");
			auto p = ocean->AddComponent<StaticMeshComponent>();
			p->SetStaticMesh(MeshFactory::CreatePlane(2000, 2000, 200));
			p->SetMaterial(0, oceanMat);
		}

		{
			auto gameObject = mCurrentWorld->CreateGameObject("GameObject3");
			gameObject->AddComponent<PhysicsComponent>();
			gameObject->AddComponent<BoxColliderComponent>()->Extents = {50.f, .5f, 50.f};
		}

		{
			auto gameObject = mCurrentWorld->CreateGameObject("GameObject3");
			auto c = gameObject->AddComponent<CameraComponent>();
			c->IsPrimary = false;
			c->Camera.SetPerspective(45.f, 16.f / 9.f, 0.1f, 2000.f);
			gameObject->GetComponent<TransformComponent>()->SetTransform(FTransform::LookAt({0.f, 0.f, 0.f}, {0.f, 10.f, 10.f}));
		}

		{

			mDirectionalLight = mCurrentWorld->CreateGameObject("Main Light");
			auto c = mDirectionalLight->AddComponent<DirectionalLightComponent>();
			mDirectionalLight->SetLocalTransform(FTransform::FromForwardVector({1, -1, 0}));
			c->Color = FColor(1.f, 1.f, 1.f, 10.f);
		}

		{
			auto sky = mCurrentWorld->CreateGameObject("Sky");
			mSkyMaterial = sky->AddComponent<SkyComponent>()->GetMaterial();
		}

		mCurrentWorld->Begin();

		// Renderer::Get().Line.DrawPersistent(0.0f, [this](LineRenderer &line) { line.DrawGrid({}); });
	}

	void WorldLayer::OnUpdate(float dt)
	{
		mCameraController.Update(dt);

		mCurrentWorld->Update(dt);

		// auto &t = mDirectionalLight->GetLocalTransform();
		// t.Rotation.x += dt * 10.0f;
		// mDirectionalLight->SetLocalTransform(t);
	}

	void WorldLayer::OnRender(Renderer &renderer)
	{
		auto fps = FPSCounter::Get().GetFPS();

		mRenderer->Begin(mCamera.GetProjection(), mCamera.GetView());

		mCurrentWorld->Render(*mRenderer, renderer);

		renderer.Quad.DrawText(*mFont, 1.0f, std::format("{}", fps));

		if (mAudioComponent && mAudioComponent->Audio)
		{
			auto playbackPos = mAudioComponent->Audio->GetPlaybackPosition();
			renderer.Quad.DrawText(*mFont, 1.0f, std::format("Audio Pos: {}", playbackPos.to_string()), {}, {{0, 3, 0}});
		}

		mRenderer->End();

		mSceneOutput->SetTexture("Scene", {mRenderer->GetOutput()});

		auto &pass = renderer.BeginPass("RenderToScreen", EPassType::Present);
		pass.BeginPhase(EPhaseType::Graphics);
		pass.UseTexture(mRenderer->GetOutput(), EImageUsage::ColorRead);
		pass.Emplace<CmdBindPipeline>()(mSceneOutputPipeline);
		pass.Emplace<CmdBindMaterial>()(mSceneOutput.get());
		pass.Emplace<CmdDrawFullScreen>();
		pass.EndPhase();
		renderer.EndPass();
	}

	void WorldLayer::OnGuiRender()
	{
		if (ImGui::Begin("World Layer"))
		{
			if (ImGui::Button("Reset World"))
			{
				mCurrentWorld->End();
				mCurrentWorld->Begin();
			}

			ImGui::Text("FPS: %.2f", FPSCounter::Get().GetFPS());

			if (mAudioComponent && mAudioComponent->Audio)
				ImGui::Text("Audio Position: {}", mAudioComponent->Audio->GetPlaybackPosition().to_string());

			if (ImGui::Button("Load Audio"))
			{
				// Add your audio loading logic here
				auto audioFile = Platform::OpenFile("Wav Files (*.wav)|*.wav|MP3 Files (*.mp3)|*.mp3|OGG Files (*.ogg)|*.ogg", "Open Audio File");
				if (audioFile)
				{
					auto handle = mAssetManager.ImportAsset(audioFile);
					mAudioComponent->Audio->Stop();

					mAudioComponent->Audio = handle;
					mAudioComponent->Audio->Play();
				}
			}
		}

		ImGui::End();

		if (ImGui::Begin("Sky Controls"))
		{
			static int prod = 0;

			if (Inspect::get().inspect("Procedural", prod))
				mSkyMaterial->SetProcedural(prod != 0);

			if (mSkyMaterial->IsProcedural() && ImGui::Button("Bake IBL"))
				mSkyMaterial->RequestBake();

			auto parameters = mSkyMaterial->GetBakeParameters();
			bool parametersChanged = false;
			if (Inspect::get().inspect("Sun Direction", parameters.SunDirection))
				parametersChanged = true;
			if (Inspect::get().inspect("Overcast", parameters.Overcast))
				parametersChanged = true;
			if (Inspect::get().inspect("Dark", parameters.Dark))
				parametersChanged = true;
			if (Inspect::get().inspect("Flash Intensity", parameters.Flash))
				parametersChanged = true;

			if (parametersChanged)
				mSkyMaterial->SetBakeParameters(parameters);
		}

		ImGui::End();
	}

	void WorldLayer::OnEvent(Event &e)
	{
		EventDispatcher dispatcher(e);
		dispatcher.Dispatch(this, &WorldLayer::OnWindowResize);
	}

	void WorldLayer::OnDetach()
	{
		mCurrentWorld->End();
	}

	bool WorldLayer::OnWindowResize(WindowResizeEvent &e)
	{
		mRenderer->Resize({e.x, e.y});
		mCurrentWorld->Resize(e.x, e.y);
		return false;
	}
} // namespace BHive