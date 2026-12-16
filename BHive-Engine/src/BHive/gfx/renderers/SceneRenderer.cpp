#include "core/math/boundingbox/AABB.h"
#include "core/math/Transform.h"
#include "core/math/volumes/SphereVolume.h"
#include "gfx/Camera.h"
#include "gfx/BufferBase.h"
#include "gfx/factories/GFXFactories.h"
#include "gfx/mesh/SkeletalMesh.h"
#include "gfx/Query.h"
#include "gfx/ShaderManager.h"
#include "gfx/Texture.h"
#include "gfx/material/TerrainMaterial.h"
#include "RenderBatch.h"
#include "Renderer.h"
#include "SceneRenderer.h"
#include "core/Time.h"

namespace BHive
{

	void SceneRenderer::Init(const glm::uvec2 &size)
	{
		mSize = size;

		InitResourceSets();

		mRenderQueue = CreateRef<FRenderQueue>();
		mRenderQueue->Init(MAX_OBJECTS);

		mRenderBatches.resize(2);
		mRenderBatches[0] = CreateRef<RenderBatch>(mRenderQueue, MAX_OBJECTS);
		mRenderBatches[1] = CreateRef<RenderBatch>(mRenderQueue, MAX_OBJECTS);
		mShadowBatch = CreateScope<RenderBatch>(mRenderQueue, MAX_OBJECTS);

		// Initialize the framebuffer or any other resources needed for rendering
		FramebufferSpecification specs;
		specs.Size = size;
		specs.Attachments.AddColorAttachment({FTextureCreateInfo{.Format = EFormat::RGBA32F, .WrapMode = EWrapMode::CLAMP_TO_EDGE}});
		specs.Attachments.SetDepthAttachment({FTextureCreateInfo{.Format = EFormat::DEPTH24_STENCIL8, .WrapMode = EWrapMode::CLAMP_TO_EDGE}});
		specs.DebugName = "SceneRenderer";

		mFramebuffer = FramebufferFactory::Create(specs);

		mCameraUBO = BufferFactory::Create(sizeof(SceneView), EBufferType::UniformBuffer, EBufferLifetime::Dynamic, nullptr, "Scene camera data");
		mBoneBuffer = BufferFactory::Create(BONE_BUFFER_SIZE, EBufferType::StorageBuffer, EBufferLifetime::Dynamic, nullptr, "Scene bone data");
		mBoneData.reserve(200 * MAX_OBJECTS);

		for (uint32_t i = 0; i < 2; i++)
		{
			const char *batchName = i == 0 ? "Opaque" : "Transparent";
			const std::string instanceDataName = std::string("Scene ") + batchName + " instance data";
			const std::string indirectDataName = std::string("Scene ") + batchName + " indirect commands";
			const std::string visibleDataName = std::string("Scene ") + batchName + " visibility";
			mInstanceDataBuffer[i] = BufferFactory::Create(OBJECT_BUFFER_SIZE, EBufferType::StorageBuffer, EBufferLifetime::Dynamic, nullptr, instanceDataName.c_str());
			mIndirectDrawBuffer[i] = BufferFactory::Create(
				DRAWCOMMAND_BUFFER_SIZE, EBufferType::StorageBuffer | EBufferType::IndirectBuffer, EBufferLifetime::Dynamic, nullptr, indirectDataName.c_str()
			);
			mVisibleBuffer[i] = BufferFactory::Create(VISIBILITY_BUFFER_SIZE, EBufferType::StorageBuffer, EBufferLifetime::Dynamic, nullptr, visibleDataName.c_str());
			mInstanceDataBufferCapacity[i] = OBJECT_BUFFER_SIZE;
			mIndirectDrawBufferCapacity[i] = DRAWCOMMAND_BUFFER_SIZE;
			mVisibleBufferCapacity[i] = VISIBILITY_BUFFER_SIZE;
			mFrustrumOcclusionMaterial[i] = Material("FrustumOcclusion.glsl");
		}
		mFrustumMaterial = Material("Frustum.glsl");
		mPresentMaterial = Material("Scene.glsl");
		auto presentPipelineState = Pipeline::GetDefaultGraphicsPipelineState();
		presentPipelineState.Raster.CullEnabled = false;
		presentPipelineState.Depth.DepthTest = false;
		presentPipelineState.Depth.DepthWrite = false;
		presentPipelineState.Blend.Enabled = false;
		mPresentPipeline = PipelineFactory::Create(presentPipelineState);

		auto skyPipelineState = Pipeline::GetDefaultGraphicsPipelineState();
		skyPipelineState.Raster.CullEnabled = false;
		skyPipelineState.Depth.DepthTest = false;
		skyPipelineState.Depth.DepthWrite = false;
		skyPipelineState.Blend.Enabled = false;
		mSkyPipeline = PipelineFactory::Create(skyPipelineState);

		mPostProcessStack.Init(size);
		mLights.Init();
		mShadows.Init();

		InitPipelines();

		BindResourceSets();
	}

	void SceneRenderer::SetEnvironmentTexture(Ref<Texture2D> hdr)
	{
		mEnvironment.SetHDR(hdr);
		if (mEnvironment.Update())
			BindEnvironmentMaps();
	}

	void SceneRenderer::Begin(const glm::mat4 &projection, const glm::mat4 &view)
	{
		auto &renderer = Renderer::Get();
		renderer.BeginBatching();
		mLights.BeginRecording();
		mShadows.BeginRecording();

		mRenderQueue->BuildQueue(view);

		SetCamera(projection, view);
		mSceneView.Time = Time::Raw();
		mSkyMaterial.reset();
	}

	void SceneRenderer::End()
	{
		mLights.EndRecording();
		if (mEnvironment.Update())
			BindEnvironmentMaps();

		mRenderBatches[0]->Build(mRenderQueue->Opaque);
		mRenderBatches[1]->Build(mRenderQueue->Transparent);
		mShadowBatch->Build(mRenderQueue->ShadowPassRenderData);

		auto &renderer = Renderer::Get();

		FPassState states[2];
		states[0].Color = {EAttachmentLoadState::Clear, EAttachmentStoreState::Store, {0.15f, 0.15f, 0.15f, 1.0f}};
		states[0].Depth = {EAttachmentLoadState::Clear, EAttachmentStoreState::Store};

		states[1].Color = {EAttachmentLoadState::Load, EAttachmentStoreState::Store, {0.1f, 0.1f, 0.1f, 1.0f}};
		states[1].Depth = {EAttachmentLoadState::Load, EAttachmentStoreState::Store};

		auto environmentMaps = mEnvironment.GetCurrentMaps();
		auto prefilter = environmentMaps.PreFilter;
		auto irradiance = environmentMaps.Irradiance;
		auto brdfLUT = mEnvironment.GetBRDFLUT();

		auto &globalPass = renderer.BeginPass("SceneGlobalData", EPassType::OffScreen);
		globalPass.BeginPhase(EPhaseType::Transfer);
		globalPass.Emplace<CmdSetBufferData>()(mCameraUBO, &mSceneView, sizeof(SceneView));
		if (!mBoneData.empty())
			globalPass.Emplace<CmdSetBufferData>()(mBoneBuffer, mBoneData.data(), sizeof(glm::mat4) * mBoneData.size());
		globalPass.EndPhase();
		renderer.EndPass();

		if (mSkyMaterial)
		{
			auto &skyPass = renderer.BeginPass("Sky", EPassType::OffScreen, states[0]);
			skyPass.BeginPhase(EPhaseType::Graphics);
			skyPass.BindResourceSet(mSceneSets.GlobalSet);
			skyPass.BindResourceSet(mSceneSets.ImageBasedLightingSet);
			skyPass.UseFramebuffer(mFramebuffer);
			skyPass.UseBuffer(mCameraUBO, EBufferUsage::UniformRead);
			skyPass.UseTexture(environmentMaps.Environment, EImageUsage::ColorRead);
			skyPass.Emplace<CmdBindPipeline>()(mSkyPipeline);
			skyPass.Emplace<CmdBindMaterial>()(mSkyMaterial.get());
			skyPass.Emplace<CmdDrawFullScreen>()();
			skyPass.EndPhase();
			renderer.EndPass();

			states[0].Color.LoadOP = EAttachmentLoadState::Load;
			states[0].Depth.LoadOP = EAttachmentLoadState::Load;
		}

		PipelinePtr pipelines[2] = {mOpaquePipeline, mTransparentPipeline};
		ResourceSetPtr objectSets[2] = {mSceneSets.OpaqueObjectSet, mSceneSets.TransparentObjectSet};
		static std::string passNames[2] = {"OpaquePass", "TransparentPass"};

		auto &shadowPass = renderer.BeginPass("Shadows", EPassType::OffScreen);
		mShadows.EndRecording(shadowPass, *mShadowBatch);
		renderer.EndPass();

		for (uint32_t i = 0; i < 2; i++)
		{
			auto &batch = *mRenderBatches[i];
			auto instanceCount = batch.InstanceCount();
			auto instanceBuffer = mInstanceDataBuffer[i];
			auto visibilityBuffer = mVisibleBuffer[i];
			auto indirectBuffer = mIndirectDrawBuffer[i];
			auto objectBufferSize = 16 + sizeof(ObjectData) * instanceCount;
			auto indirectBufferSize = sizeof(MultiDrawIndirectCommand) * batch.DrawCommands.size();
			auto visibleBufferSize = sizeof(uint32_t) * instanceCount;

			auto objectSetData = objectSets[i].As<ResourceSet>();
			uint32_t groups = (instanceCount + 255) / 256;
			if (instanceCount > 0)
			{
				if (EnsureBufferCapacity(instanceBuffer, mInstanceDataBufferCapacity[i], objectBufferSize))
				{
					objectSetData->SetBuffer(0, {});
					objectSetData->SetBuffer(0, instanceBuffer);
				}
				if (EnsureBufferCapacity(indirectBuffer, mIndirectDrawBufferCapacity[i], indirectBufferSize))
				{
					objectSetData->SetBuffer(1, {});
					objectSetData->SetBuffer(1, indirectBuffer);
				}
				if (EnsureBufferCapacity(visibilityBuffer, mVisibleBufferCapacity[i], visibleBufferSize))
				{
					objectSetData->SetBuffer(2, {});
					objectSetData->SetBuffer(2, visibilityBuffer);
				}

				auto &batchData = renderer.BeginPass("Set Batch Data", EPassType::OffScreen);
				batchData.BeginPhase(EPhaseType::Transfer);
				batchData.Emplace<CmdClearBuffer>()(visibilityBuffer);
				batchData.Emplace<CmdSetBufferData>()(instanceBuffer, &instanceCount, sizeof(uint32_t));
				batchData.Emplace<CmdSetBufferData>()(instanceBuffer, batch.ObjectDatas.data(), sizeof(ObjectData) * instanceCount, 16U);
				batchData.Emplace<CmdSetBufferData>()(indirectBuffer, batch.DrawCommands.data(), sizeof(MultiDrawIndirectCommand) * batch.DrawCommands.size());
				batchData.EndPhase();
				renderer.EndPass();

				auto &occlusionPass = renderer.BeginPass("Occlusion " + passNames[i], EPassType::OffScreen);
				occlusionPass.BeginPhase(EPhaseType::Compute);
				occlusionPass.BindResourceSet(mSceneSets.GlobalSet);
				occlusionPass.BindResourceSet(objectSets[i]);
				occlusionPass.UseBuffer(indirectBuffer, EBufferUsage::StorageWrite);
				occlusionPass.UseBuffer(visibilityBuffer, EBufferUsage::StorageWrite);
				occlusionPass.UseBuffer(instanceBuffer, EBufferUsage::StorageRead);
				occlusionPass.UseBuffer(mCameraUBO, EBufferUsage::UniformRead);
				occlusionPass.Emplace<CmdBindMaterial>()(&mFrustrumOcclusionMaterial[i]);
				occlusionPass.Emplace<CmdDispatch>()(groups, 1, 1);
				occlusionPass.EndPhase();
				renderer.EndPass();
			}

			// render scene passes
			auto &pass = renderer.BeginPass("Scene " + passNames[i], EPassType::OffScreen, states[i]);
			pass.BeginPhase(EPhaseType::Graphics);

			///-------------------------------------
			/// Bind Sets
			///-------------------------------------
			pass.BindResourceSet(mSceneSets.GlobalSet);
			pass.BindResourceSet(objectSets[i]);
			pass.BindResourceSet(mSceneSets.LightingSet);
			pass.BindResourceSet(mSceneSets.ShadowSet);
			pass.BindResourceSet(mSceneSets.ImageBasedLightingSet);

			pass.UseFramebuffer(mFramebuffer);
			pass.UseTexture(prefilter, EImageUsage::ColorRead);
			pass.UseTexture(irradiance, EImageUsage::ColorRead);
			pass.UseTexture(brdfLUT, EImageUsage::ColorRead);
			pass.UseBuffer(mCameraUBO, EBufferUsage::UniformRead);
			pass.UseBuffer(mLights.GetDirectionalLightBuffer(), EBufferUsage::StorageRead);
			pass.UseBuffer(mLights.GetLocalLightBuffer(), EBufferUsage::StorageRead);
			pass.UseBuffer(instanceBuffer, EBufferUsage::StorageRead);
			pass.UseBuffer(visibilityBuffer, EBufferUsage::StorageRead);

			pass.Emplace<CmdBindPipeline>()(pipelines[i]);
			batch.Draw(pass, indirectBuffer);
			pass.EndPhase();

			renderer.EndPass();
		}

		auto &pass = renderer.BeginPass("Frustum", EPassType::OffScreen, states[1]);
		pass.BeginPhase(EPhaseType::Graphics);
		pass.BindResourceSet(mSceneSets.GlobalSet);
		pass.UseFramebuffer(mFramebuffer);
		pass.Emplace<CmdBindPipeline>()(pipelines[0]);
		pass.Emplace<CmdBindMaterial>()(&mFrustumMaterial);
		pass.Emplace<CmdSetLineWidth>()(1.0f);
		pass.Emplace<CmdDraw>()(ETopologyMode::Lines, {}, 24);
		pass.EndPhase();
		renderer.EndPass();

		auto &linePass = renderer.BeginPass("Line Renderer", EPassType::OffScreen, states[1]);

		linePass.BeginPhase(EPhaseType::Graphics);
		linePass.BindResourceSet(mSceneSets.GlobalSet);
		linePass.UseFramebuffer(mFramebuffer);
		linePass.UseBuffer(mCameraUBO, EBufferUsage::UniformRead);
		renderer.EndBatching();
		linePass.EndPhase();
		renderer.EndPass();

		auto framebuffer = mFramebuffer.As<Framebuffer>();

		auto &transitionPass = renderer.BeginPass("Transition to read", EPassType::OffScreen, {});
		transitionPass.BeginPhase(EPhaseType::Transfer);
		transitionPass.UseTexture(framebuffer->GetColorAttachment(), EImageUsage::ColorRead);
		transitionPass.EndPhase();
		renderer.EndPass();

		// post process

		FPostProcessTextureSet set;
		set.SceneColor = framebuffer->GetColorAttachment();
		set.SceneDepth = framebuffer->GetDepthAttachment();
		set.PrevOutput = framebuffer->GetColorAttachment();
		mOutputTexture = mPostProcessStack.Build(renderer.GetActiveGraph(), set);
	}

	void SceneRenderer::SetViewOverride(const FView &view)
	{
		mSceneView.View.ViewProjection = view.ViewProjection;
	}

	void SceneRenderer::Submit(const DirectionalLight &light)
	{
		mLights.Submit(light);

		FShadowCascadedCreateInfo shadow{};
		shadow.LightDirection = light.GetDirection();
		shadow.CameraNearFar = mSceneView.View.NearFar.xy;
		shadow.CameraFrustum = mSceneView.Frustum;

		mShadows.SubmitDirectionalLight(shadow);
	}

	void SceneRenderer::Submit(const PointLight &light)
	{
		mLights.Submit(light);

		FShadowCubeCreateInfo shadow_info{};
		shadow_info.LightPosition = light.GetPosition();
		shadow_info.LightNearFar = {1.0f, light.GetRadius()};
		mShadows.SubmitPointLight(shadow_info);
	}

	void SceneRenderer::Submit(const SpotLight &light)
	{
		mLights.Submit(light);

		FShadowFrustumCreateInfo shadow_info{};
		shadow_info.LightDirection = light.GetDirection();
		shadow_info.LightPosition = light.GetPosition();
		shadow_info.LightAngleNearFar = {light.GetOuterAngleDegrees(), .1f, light.GetRadius()};

		mShadows.SubmitSpotLight(shadow_info);
	}

	void SceneRenderer::SubmitSky(const Ref<SkyMaterial> &material)
	{
		mSkyMaterial = material;
		if (!material)
			return;

		if (material->IsProcedural())
		{
			if (material->ConsumeBakeRequest())
				mEnvironment.SetProceduralSky(material->GetBakeParameters());
		}
		else
			mEnvironment.UseHDR();
	}

	void SceneRenderer::BindEnvironmentMaps()
	{
		const auto &maps = mEnvironment.GetCurrentMaps();
		auto set = mSceneSets.ImageBasedLightingSet.As<ResourceSet>();
		set->SetTexture(1, maps.PreFilter);
		set->SetTexture(2, maps.Irradiance);
		set->SetTexture(3, maps.Environment);
	}

	void SceneRenderer::SubmitMesh(const FMeshSubmissionRequest &info, ContextHandle &outHandle)
	{
		if (outHandle.ContextIndex != -1)
			return;

		if (!info.Mesh)
		{
			LOG_ERROR("SceneRenderer : SubmitMesh() Null Mesh ");
			return;
		}

		outHandle = mRenderQueue->AddMesh(info);

		auto &ctx = mRenderQueue->ResolveContext(outHandle);

		auto boneCount = info.BoneTransforms.size();
		auto boneOffset = (uint32_t)mBoneData.size();

		if (boneCount)
		{
			ctx.BoneOffset = boneOffset;
			ctx.BoneCount = boneCount;
			mBoneData.resize(mBoneData.size() + boneCount);

			auto &bones = info.BoneTransforms;
			mTempBones.resize(bones.size());
			std::transform(bones.begin(), bones.end(), mTempBones.begin(), [](const auto &t) { return t.ToMat4(); });

			memcpy(&mBoneData[boneOffset], mTempBones.data(), mTempBones.size() * sizeof(glm::mat4));
		}
	}

	void SceneRenderer::SubmitMesh(const FMeshSubmissionRequest &info)
	{
		mRenderQueue->AddMesh(info);
	}

	void SceneRenderer::UpdateTransform(ContextHandle requestHandle, const FTransform &t)
	{
		if (!mRenderQueue->IsHandleValid(requestHandle))
			return;

		auto &ctx = mRenderQueue->ResolveContext(requestHandle);
		ctx.Transform = t;
	}

	void SceneRenderer::UpdateInstanceTransforms(ContextHandle requestHandle, const std::vector<FTransform> &transforms)
	{
		if (!mRenderQueue->IsHandleValid(requestHandle))
			return;

		auto &ctx = mRenderQueue->ResolveContext(requestHandle);
		ctx.InstanceTransforms = transforms;
	}

	void SceneRenderer::UpdateBones(ContextHandle handle, const std::vector<AnimTransform> &bones)
	{
		if (!mRenderQueue->IsHandleValid(handle))
			return;

		auto &ctx = mRenderQueue->ResolveContext(handle);

		ASSERT(bones.size() == ctx.BoneCount);

		mTempBones.resize(bones.size());
		std::transform(bones.begin(), bones.end(), mTempBones.begin(), [](const auto &t) { return t.ToMat4(); });

		memcpy(&mBoneData[ctx.BoneOffset], mTempBones.data(), ctx.BoneCount * sizeof(glm::mat4));
	}

	void SceneRenderer::UpdateMaterials(ContextHandle h, MaterialTable materials)
	{
		mRenderQueue->UpdateMaterials(h, materials);
	}

	void SceneRenderer::SetCamera(const glm::mat4 &projection, const glm::mat4 &view)
	{
		mSceneView.View = FView::Create(projection, view);
		mSceneView.Frustum = Frustum(projection * view);
	}

	void SceneRenderer::UpdateMesh(ContextHandle requestHandle, Ref<BaseMesh> mesh)
	{
		mRenderQueue->RemoveSubmissionsForContext(requestHandle);

		if (!mesh)
			return;

		mRenderQueue->AddSubmissionsForMesh(requestHandle, mesh);

		mRenderQueue->OnQueueChanged.Broadcast();
	}

	bool SceneRenderer::EnsureBufferCapacity(BufferPtr buffer, uint32_t &capacity, size_t requiredBytes)
	{
		if (requiredBytes <= capacity)
			return false;

		if (requiredBytes > std::numeric_limits<uint32_t>::max())
			throw std::length_error("Render buffer exceeds the supported 32-bit size");

		const auto grownCapacity = static_cast<uint64_t>(capacity) * 2;
		const auto newCapacity = std::max<uint64_t>(grownCapacity, requiredBytes);
		capacity = static_cast<uint32_t>(std::min<uint64_t>(newCapacity, std::numeric_limits<uint32_t>::max()));
		buffer.As<BufferBase>()->Resize(capacity);
		return true;
	}

	void SceneRenderer::InitPipelines()
	{
		auto opaqueState = Pipeline::GetDefaultGraphicsPipelineState();
		opaqueState.Blend.Enabled = false;
		opaqueState.Depth.DepthTest = true;
		opaqueState.Depth.DepthWrite = true;

		mOpaquePipeline = PipelineFactory::Create(opaqueState);

		auto transparentState = Pipeline::GetDefaultGraphicsPipelineState();
		transparentState.Blend.Enabled = true;
		transparentState.Depth.DepthTest = true;
		transparentState.Depth.DepthWrite = false;

		mTransparentPipeline = PipelineFactory::Create(transparentState);
	}

	void SceneRenderer::InitResourceSets()
	{
		mSceneSets.GlobalSet = ResourceSetFactory::Create(RendererTemplates::Global());
		mSceneSets.OpaqueObjectSet = ResourceSetFactory::Create(RendererTemplates::Object());
		mSceneSets.TransparentObjectSet = ResourceSetFactory::Create(RendererTemplates::Object());
		mSceneSets.LightingSet = ResourceSetFactory::Create(RendererTemplates::Lighting());
		mSceneSets.ShadowSet = ResourceSetFactory::Create(RendererTemplates::Shadow());
		mSceneSets.ImageBasedLightingSet = ResourceSetFactory::Create(RendererTemplates::ImageLighting());
	}

	void SceneRenderer::BindResourceSets()
	{
		auto global = mSceneSets.GlobalSet.As<ResourceSet>();
		global->SetBuffer(0, mCameraUBO);

		auto opaqueSet = mSceneSets.OpaqueObjectSet.As<ResourceSet>();
		opaqueSet->SetBuffer(0, mInstanceDataBuffer[0]);
		opaqueSet->SetBuffer(1, mIndirectDrawBuffer[0]);
		opaqueSet->SetBuffer(2, mVisibleBuffer[0]);
		opaqueSet->SetBuffer(3, mBoneBuffer);

		auto transparentSet = mSceneSets.TransparentObjectSet.As<ResourceSet>();
		transparentSet->SetBuffer(0, mInstanceDataBuffer[1]);
		transparentSet->SetBuffer(1, mIndirectDrawBuffer[1]);
		transparentSet->SetBuffer(2, mVisibleBuffer[1]);
		transparentSet->SetBuffer(3, mBoneBuffer);

		{
			auto set = mSceneSets.LightingSet.As<ResourceSet>();
			set->SetBuffer(0, mLights.GetDirectionalLightBuffer());
			set->SetBuffer(1, mLights.GetLocalLightBuffer());
		}

		{
			auto set = mSceneSets.ShadowSet.As<ResourceSet>();
			set->SetBuffer(0, mShadows.GetBuffer());
			set->SetTexture(1, mShadows.GetDirShadowMap());
			set->SetTexture(2, mShadows.GetPointShadowMap());
			set->SetTexture(3, mShadows.GetSpotShadowMap());
		}

		auto imageBasedLightingSet = mSceneSets.ImageBasedLightingSet.As<ResourceSet>();
		imageBasedLightingSet->SetTexture(0, mEnvironment.GetBRDFLUT());

		mShadows.SetBoneBuffer(mBoneBuffer);
	}

	void SceneRenderer::Resize(const glm::uvec2 &size)
	{
		if (!Framebuffer::IsValidFramebufferSize(size))
			return;

		mSize = size;

		mFramebuffer.As<Framebuffer>()->Resize(size);

		mPostProcessStack.Init(size);
	}

	void SceneRenderer::RenderToScreen()
	{
		if (!mOutputTexture)
		{
			LOG_ERROR("SceneRenderer::RenderToScreen called before rendering a scene");
			return;
		}

		mPresentMaterial.SetTexture("Scene", TextureBinding(mOutputTexture));

		auto &renderer = Renderer::Get();
		auto &pass = renderer.BeginPass("Scene Output", EPassType::Present);
		pass.BeginPhase(EPhaseType::Graphics);
		pass.UseTexture(mOutputTexture, EImageUsage::ColorRead);
		pass.Emplace<CmdBindPipeline>()(mPresentPipeline);
		pass.Emplace<CmdBindMaterial>()(&mPresentMaterial);
		pass.Emplace<CmdDrawFullScreen>()();
		pass.EndPhase();
		renderer.EndPass();
	}

	void SceneRenderer::AddPostProcessMaterial(const Ref<PostProcessMaterial> &mat)
	{
		mPostProcessStack.Add(mat);
	}

	void SceneRenderer::RemovePostProcessMaterial(const std::string &name)
	{
		// std::erase_if(mPostProcessStack.Materials, [name](auto &e) { return e->GetName() == name; });
	}

	void SceneRenderer::ClearPostProcessEffects()
	{
		// mPostProcessStack.Materials.clear();
	}
} // namespace BHive