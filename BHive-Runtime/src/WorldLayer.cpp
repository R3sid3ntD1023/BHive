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

#include "inspectors/Inspect.h"
#include "audio/AudioContext.h"
#include "core/subsystem/SubSystem.h"

#include "project/Project.h"

namespace BHive
{
	struct OceanModifier : public INavModifier
	{
		void Apply(NavigationGrid &grid) const override
		{
			for (int y = 0; y < grid.Height; ++y)
			{
				for (int x = 0; x < grid.Width; ++x)
				{
					auto &cell = grid.GetCell(x, y);
					if (cell.Height <= 0.0f)
						cell.Walkable = false;
				}
			}
		}
	};

	UUID sGameObjectID{NullID_t{}};
	UUID sMeshID("00000000-0000-0000-0000-000000000001");
	UUID sMaterialID("00000000-0000-0000-0000-000000000002");
	UUID sPlaneMeshID("00000000-0000-0000-0000-000000000003");
	OceanModifier modifier;
	MaterialTable sFernMaterials;

	void WorldLayer::OnAttach(Application &app)
	{

		Project::LoadProject(ENGINE_PATH "/../projects/DinoIsland/DinoIsland.bhproj");
		auto project = Project::GetActive();

		if (project)
		{

			LOG_INFO("Loaded project: {}", Project::GetProjectName());
			rttr::library lib(Project::GetModulePath().string());
			if (!lib.load())
			{
				LOG_ERROR("Failed to load DinoIsland.dll");
			}

			mAssetManager = EditorAssetManager(Project::GetResourceDirectory());
		}
		else
		{
			LOG_ERROR("Failed to load project");
		}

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

		mSceneOutput = CreateRef<Material>("Scene.glsl");
		mSceneOutputPipeline = PipelineFactory::Create(Pipeline::GetDefaultGraphicsPipelineState());

		mFont = FontFactory::Create(ENGINE_PATH "/data/fonts/Roboto/Roboto-Regular.ttf", 16.f);

		AssetManager::SetAssetManager(&mAssetManager);

		auto decompressedEnv = TextureImporter::FromFile(ENGINE_PATH "/data/hdr/kloofendal_43d_clear_puresky_1k.hdr");
		auto env = CreateRef<Texture2D>(decompressedEnv.Size, decompressedEnv.CreateInfo, decompressedEnv.Data);
		mRenderer->SetEnvironmentTexture(env);

		auto mesh = CreateSphere(1.f);
		auto material = CreateRef<StandardMaterial>();
		auto plane = CreatePlane(2000, 2000, 200);

		mAssetManager.RegisterAsset(material, "StandardMaterial", sMaterialID);
		mAssetManager.RegisterAsset(mesh, "Sphere", sMeshID);
		mAssetManager.RegisterAsset(plane, "Plane", sPlaneMeshID);

		if (auto scene = Project::GetConfiguration().StartScene; scene != NullID)
		{
			mCurrentWorld = AssetManager::GetAsset<World>(scene);
		}

		if (!mCurrentWorld)
		{
			mCurrentWorld = CreateRef<World>();
			InitScene(mCurrentWorld);
			LOG_INFO("Created new world");
		}
		else
		{
			LOG_INFO("Loaded start scene: {}", mCurrentWorld->GetHandle().ToString());
		}

		mCurrentWorld->Resize(size.x, size.y);
		mCurrentWorld->Begin();

		auto &navSystem = mCurrentWorld->GetNavigationSystem();
		auto &grid = navSystem.GetGrid();
		grid.CellSize = 10.f;
		grid.Width = 200;
		grid.Height = 200;
		grid.Origin = {1000, 1000};
		grid.Initialize();

		navSystem.Register(&modifier);
		navSystem.ReBuild();

		// Renderer::Get().Line.DrawPersistent(0.0f, [this](LineRenderer &line) { line.DrawGrid({}); });
	}

	void WorldLayer::OnUpdate(float dt)
	{
		mCameraController.Update(dt);

		mCurrentWorld->Update(dt);

		// auto &t = mDirectionalLight->GetLocalTransform();
		// t.Rotation.x += dt * 10.0f;
		// mDirectionalLight->SetLocalTransform(t);

		if (sGameObjectID)
		{
			auto go = mCurrentWorld->GetGameObject(sGameObjectID);
			auto bt = go->GetComponent<BehaviorTreeComponent>()->GetTreeInstance();
			auto status = bt->GetStatus();
		}

		FAudioListener mAudioListener{};
		mAudioListener.Position = glm::vec3(glm::inverse(mCamera.GetView())[3]);
		mAudioListener.Forward = mCamera.GetForward();
		mAudioListener.Up = mCamera.GetUp();
		GetSubSystem<AudioContext>().SetListener(mAudioListener);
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

			if (ImGui::Button("Save World"))
			{
				auto jsonOutput = Project::GetResourceDirectory() / "Island.json";

				std::ofstream out(jsonOutput, std::ios::out);
				cereal::JSONOutputArchive ar(out);
				ar(*mCurrentWorld);

				LOG_INFO("Saved World");
			}

			ImGui::Text("FPS: %.2f", FPSCounter::Get().GetFPS());

			if (mAudioComponent && mAudioComponent->Audio)
				ImGui::Text("Audio Position: {}", mAudioComponent->Audio->GetPlaybackPosition().to_string());

			if (ImGui::Button("Load Audio"))
			{
				// Add your audio loading logic here
				auto audioFile = Platform::OpenFile("Wav Files (*.wav)|*.wav|MP3 Files (*.mp3)|*.mp3|OGG Files (*.ogg)|*.ogg", "Open Audio File");
				if (audioFile && mAudioComponent)
				{
					auto handle = mAssetManager.ImportAsset(audioFile);
					if (handle)
					{
						auto audio = AssetHandle<AudioSource>(handle);
						audio->SetSpatial(true);
						if (mAudioComponent->Audio)
							mAudioComponent->Audio->Stop();

						mAudioComponent->Audio = audio;
						const auto position = mAudioComponent->GetWorldTransform().Translation;
						audio->SetPosition(position.x, position.y, position.z);
						audio->Play();
					}
				}
			}

			static ContextHandle handle{};
			static Ref<Material> mat = CreateRef<Material>("NavMesh.glsl");

			mat->SetSurfaceType(ESurfaceType::Transparent);
			static int mode = 0;
			static float alpha = .5f;

			auto &navSystem = mCurrentWorld->GetNavigationSystem();
			static NavigationGrid grid = navSystem.GetGrid();

			ImGui::SeparatorText("NavMesh");

			if (Inspect().get().inspect("Mode", mode))
			{
				mat->SetParam("uMode", mode);
			}

			if (Inspect().get().inspect("Alpha", alpha))
			{
				mat->SetParam("uAlpha", alpha);
			}

			if (Inspect().get().inspect("Origin", grid.Origin))
				mat->SetParam("uOrigin", grid.Origin);

			Inspect().get().inspect("Width", grid.Width);
			Inspect().get().inspect("Height", grid.Height);

			if (Inspect().get().inspect("Cell Size", grid.CellSize))
				mat->SetParam("uCellSize", grid.CellSize);

			if (ImGui::Button("Rebuild Navigation"))
			{
				grid.Initialize();

				navSystem.GetGrid() = grid;
				navSystem.UnRegister(&modifier);
				navSystem.Register(&modifier);

				navSystem.ReBuild();
			}

			if (ImGui::Button("Show NaveMesh"))
			{
				auto data = grid.BuildMesh();
				mGridmesh = CreateRef<StaticMesh>(data);

				if (!handle)
				{

					mat->SetParam("uMode", mode);
					mat->SetParam("uAlpha", alpha);
					mat->SetParam("uOrigin", grid.Origin);
					mat->SetParam("uCellSize", grid.CellSize);

					MaterialTable materials{1};
					materials.Set(0, mat);

					FMeshSubmissionRequest r{};
					r.Mesh = mGridmesh;
					r.Materials = materials;
					mRenderer->SubmitMesh(r, handle);
				}
				else
				{
					mRenderer->UpdateMesh(handle, mGridmesh);
				}
			}
		}

		ImGui::End();

		if (ImGui::Begin("Assets"))
		{
			for (auto &[id, m] : mAssetManager.GetAssetRegistry())
			{
				ImGui::SeparatorText(id.ToString().c_str());

				auto n = m.Name;
				auto h = m.Handle.ToString();
				auto p = m.SourcePath.string();
				auto st = m.SourceTimeStamp;
				auto t = m.Type.get_name();

				auto str = std::format("Name: {} \n\r Handle: {} \r\n SourcePath: {} \r\n TimeStamp: {} \r\n Type: {} \r\n", n, h, p, st, t.data());
				ImGui::Text(str.c_str());
			}

			for (auto mat : sFernMaterials.GetAll())
			{
				auto &metaData = mAssetManager.GetMetaData(mat.GetID());
				auto asset = mAssetManager.GetAsset(mat.GetID());
				if (Inspect::get().inspect(metaData.Name, asset))
					mAssetManager.ExportAsset(asset, metaData.Name + ".asset");
			}
		}

		ImGui::End();

		if (ImGui::Begin("Sky Controls"))
		{
			static int prod = 0;

			if (mSkyMaterial)
			{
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

	void WorldLayer::InitScene(Ref<World> world)
	{
		auto handle = mAssetManager.ImportAsset("E://Files//Mods//Resident Evil 4  - The Mercenaries - Leon Theme.wav");
		auto texture = mAssetManager.ImportAsset("C:\\Users\\dariu\\Documents\\BHive\\projects\\Mario\\resources\\NES - Super Mario Bros - Tileset.png");
		auto fern = mAssetManager.ImportAsset(ENGINE_PATH "/../../Game/assets/models/fern.glb");

		auto sprite = CreateRef<Sprite>(texture, glm::vec2{0, 0}, glm::vec2{1, 1});
		auto spriteHandle = mAssetManager.RegisterExternalAsset(sprite, "Sprite");

		auto oceanMat = CreateRef<OceanMaterial>();
		auto oceanMatID = mAssetManager.RegisterExternalAsset(oceanMat, "OceanMaterial");

		auto terrainAsset = CreateRef<TerrainAsset>();
		TerrainImporter::Import(*terrainAsset, "C:\\Users\\dariu\\Documents\\Game\\assets\\textures\\hawaii_height_map.png");
		auto terrainMaterial = CreateRef<TerrainMaterial>();
		auto terrainID = mAssetManager.RegisterExternalAsset(terrainAsset, "Terrain");
		auto terrainMaterialID = mAssetManager.RegisterExternalAsset(terrainMaterial, "TerrainMaterial");

		auto btAsset = CreateRef<BehaviorTreeAsset>();
		auto btHandle = mAssetManager.RegisterExternalAsset(btAsset, "Trees/HerbivoreAI");

		try
		{
			auto input = Project::GetResourceDirectory() / "Trees/HerbivoreAI.json";
			auto output = "Trees/HerbivoreAI.asset";

			{
				std::ifstream in(input);
				cereal::JSONInputArchive ar(in);
				btAsset->Serialize(ar);
			}

			mAssetManager.ExportAsset(btAsset, output);
		}
		catch (const std::exception &e)
		{
			ASSERT(false, "{}", e.what());
		}

		if (handle)
		{
			auto gameObject = mCurrentWorld->CreateGameObject("Mario");
			gameObject->AddComponent<PhysicsComponent>();
			gameObject->AddComponent<SphereColliderComponent>();
			gameObject->GetComponent<TransformComponent>()->SetTransform({{0.f, 1.f, 0.f}});

			auto sc = gameObject->AddComponent<SpriteComponent>();
			sc->Sprite = spriteHandle;
		}

		{
			auto gameObject = mCurrentWorld->CreateGameObject("Dinosaur");
			sGameObjectID = gameObject->GetID();

			auto p = gameObject->AddComponent<PhysicsComponent>();
			p->Settings.BodyType = EBodyType::Dynamic;
			p->Settings.AngularLockAxis = AxisXZ;
			p->Settings.InitialVelocity = {1.f, 0.f, 0.f};
			gameObject->AddComponent<SphereColliderComponent>();
			gameObject->GetComponent<TransformComponent>()->SetTransform({{0.f, 200.f, 0.f}});
			auto noise = gameObject->AddComponent<NoiseEmitterComponent>();
			noise->Radius = 10.f;
			noise->DebugDrawEnabled = true;

			if (handle)
			{
				auto audio = AssetHandle<AudioSource>(handle);
				audio->SetSpatial(true);
				mAudioComponent = gameObject->AddComponent<AudioComponent>();
				mAudioComponent->Audio = audio;
				mAudioComponent->AutoPlay = true;
			}

			auto perception = gameObject->AddComponent<AIPerceptionComponent>();
			perception->AddStimulus<SightStimulus>();
			perception->AddStimulus<NoiseStimulus>();
			perception->AddStimulus<TouchStimulus>();
			perception->AddStimulus<DamageStimulus>();
			perception->DebugDrawEnabled = true;

			auto bt = gameObject->AddComponent<BehaviorTreeComponent>();
			bt->TreeAsset = btHandle;

			auto smp = gameObject->AddComponent<StaticMeshComponent>();
			smp->SetStaticMesh(sMeshID);
			smp->SetMaterial(0, sMaterialID);
		}

		{
			auto &f0 = terrainAsset->Foilage.emplace_back();
			f0.Mesh = fern;
			auto fern_assets = mAssetManager.GetAdditionalAssetHandles(fern);
			for (auto &h : fern_assets)
			{
				if (AssetManager::GetAssetType(h).is_derived_from<Material>())
				{
					f0.Materials.Add(h);
				}
			}
			f0.Placements = {FTransform{}, FTransform{{0, 20, 0}}};
			sFernMaterials = f0.Materials;

			terrainAsset->Parameters.Resolution = 512;
			terrainAsset->Parameters.WorldHalfSize = 1000;
			terrainAsset->Parameters.Scale = 50.0f;

			auto terrain = mCurrentWorld->CreateGameObject("Terrain");
			terrain->AddComponent<PhysicsComponent>();
			auto comp = terrain->AddComponent<TerrainComponent>();
			comp->SetTerrainAsset(terrainID);
			comp->SetMaterial(terrainMaterialID);
			auto &t = comp->GetTerrain();

			FShoreParameters shoreParameters{};
			shoreParameters.Extent = 1600;
			t.GenerateShoreMap(shoreParameters);
			auto shoreMap = t.GetShoreMap();

			mAssetManager.ExportAsset(shoreMap, "ShoreMap.asset");
			auto shoreID = mAssetManager.RegisterExternalAsset(shoreMap, "ShoreMap");

			oceanMat->SetFlags(EMaterialFlags::DoubleSided);
			oceanMat->SetSurfaceType(ESurfaceType::Transparent);
			oceanMat->SetShoreMap(shoreID);
			oceanMat->SetCenter(shoreParameters.Center);
			oceanMat->SetShoreExtent(shoreParameters.Extent);
			oceanMat->SetWindDirection(glm::vec2(1, 0));

			auto ocean = mCurrentWorld->CreateGameObject("Ocean");
			auto p = ocean->AddComponent<StaticMeshComponent>();
			p->SetStaticMesh(sPlaneMeshID);
			p->SetMaterial(0, oceanMatID);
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

		mAssetManager.ExportAsset(sprite, "Sprite.asset");
		mAssetManager.ExportAsset(oceanMat, "OceanMaterial.asset");
		mAssetManager.ExportAsset(terrainAsset, "Terrain.asset");
		mAssetManager.ExportAsset(terrainMaterial, "TerrainMaterial.asset");
		mAssetManager.ExportAsset(mCurrentWorld, "Island.asset");

		LOG_INFO("Saved Initial World");
	}
} // namespace BHive