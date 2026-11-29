#include "PMREMGenerator.h"
#include "Renderer.h"
#include "gfx/Framebuffer.h"
#include "gfx/Pipeline.h"
#include "gfx/RenderCommand.h"
#include "gfx/ShaderManager.h"
#include "gfx/Texture.h"
#include "gfx/factories/MaterialFactory.h"
#include "gfx/factories/TextureFactory.h"

namespace BHive
{
#define PMREM_EQUIRECTANGULAR "Equirectangular.glsl"
#define PMREM_CONVOLUTION "Irradiance.glsl"
#define PMREM_PREFILTER "PrefilterEnvironment.glsl"
#define PMREM_BRDFLUT "BRDFLut.glsl"
#define PMREM_SKY "SkyToCube.glsl"

	namespace
	{
		void AddFilteredMaps(
			FPass &pass,
			const PMREMResult &environmentTextures,
			const PMREMSettings &settings,
			Material &convolutionMaterial,
			Material &prefilterMaterial
		)
		{
			convolutionMaterial.SetTexture("environmentMap", TextureBinding(environmentTextures.Environment));
			convolutionMaterial.SetTexture("irradianceMap", TextureBinding(environmentTextures.Irradiance, 0, 0));
			convolutionMaterial.SetParam("u_width", MaterialParam(settings.IrradianceSize));
			convolutionMaterial.SetParam("u_height", MaterialParam(settings.IrradianceSize));

			prefilterMaterial.SetTexture("environmentMap", TextureBinding(environmentTextures.Environment));
			prefilterMaterial.SetParam("u_envResolution", MaterialParam(settings.EnvironmentMapSize));

			pass.BeginPhase(EPhaseType::Compute);
			pass.UseTexture(environmentTextures.Environment, EImageUsage::ComputeSampled);
			pass.UseTexture(environmentTextures.Irradiance, EImageUsage::ComputeStorageWrite, {0, 1, 0, 6});
			pass.Emplace<CmdBindMaterial>()(&convolutionMaterial);
			pass.Emplace<CmdDispatch>()((settings.IrradianceSize + 7) / 8, (settings.IrradianceSize + 7) / 8, 1);
			pass.EndPhase();

			for (uint32_t mip = 0; mip < settings.PrefilterMipLevels; mip++)
			{
				uint32_t size = settings.PrefilterMapSize >> mip;
				if (size == 0)
					size = 1;

				const float roughness = static_cast<float>(mip) / static_cast<float>(settings.PrefilterMipLevels - 1);
				prefilterMaterial.SetTexture("imgOutput", TextureBinding(environmentTextures.PreFilter, mip))
					.SetParam("u_roughness", MaterialParam(roughness))
					.SetParam("u_mip_level", MaterialParam(static_cast<int32_t>(mip)))
					.SetParam("u_width", MaterialParam(size))
					.SetParam("u_height", MaterialParam(size));

				pass.BeginPhase(EPhaseType::Compute);
				pass.UseTexture(environmentTextures.Environment, EImageUsage::ComputeSampled);
				pass.UseTexture(environmentTextures.PreFilter, EImageUsage::ComputeStorageWrite, {mip, 1, 0, 6});
				pass.Emplace<CmdBindMaterial>()(&prefilterMaterial);
				pass.Emplace<CmdDispatch>()((size + 7) / 8, (size + 7) / 8, 6);
				pass.EndPhase();
			}
		}
	} // namespace

	void PMREMGenerator::Initialize(const PMREMSettings &settings)
	{
		mSettings = settings;
	}

	PMREMResult PMREMGenerator::GenerateEnvironmentMaps(Ref<Texture2D> hdr)
	{
		auto environmentTextures = InitializeTextures();

		Material EquirectangularMaterial = Material(PMREM_EQUIRECTANGULAR);
		Material ConvolutionMaterial = Material(PMREM_CONVOLUTION);
		Material PrefilterMaterial = Material(PMREM_PREFILTER);

		EquirectangularMaterial.SetTexture("equirectangularMap", TextureBinding(hdr));
		EquirectangularMaterial.SetTexture("imgOutput", TextureBinding(environmentTextures.Environment, 0, 0));
		EquirectangularMaterial.SetParam("u_width", MaterialParam(mSettings.EnvironmentMapSize));
		EquirectangularMaterial.SetParam("u_height", MaterialParam(mSettings.EnvironmentMapSize));

		Graph graph;
		auto &pass = graph.AddPass("Generate PMREM Maps", EPassType::OffScreen);

		// Phase 0 : equirectangular -> cubemap
		pass.BeginPhase(EPhaseType::Compute);
		pass.UseTexture(hdr, EImageUsage::ComputeSampled);
		pass.UseTexture(environmentTextures.Environment, EImageUsage::ComputeStorageWrite, {0, 1, 0, 6});
		pass.Emplace<CmdBindMaterial>()(&EquirectangularMaterial);
		pass.Emplace<CmdDispatch>()((mSettings.EnvironmentMapSize + 7) / 8, (mSettings.EnvironmentMapSize + 7) / 8, 1);
		pass.EndPhase();

		// Phase 1 : generate mipmaps for environment
		pass.BeginPhase(EPhaseType::Transfer);
		pass.Emplace<CmdGenerateMipMaps>()(environmentTextures.Environment->GetTextureID());
		pass.EndPhase();

		AddFilteredMaps(pass, environmentTextures, mSettings, ConvolutionMaterial, PrefilterMaterial);

		Renderer::Get().ExecuteGraph(graph);

		return environmentTextures;
	}

	PMREMResult PMREMGenerator::GenerateEnvironmentMaps(const FSkyBakeParameters &parameters)
	{
		auto environmentTextures = InitializeTextures();

		Material SkyBakeMaterial = Material(PMREM_SKY);
		SkyBakeMaterial.SetTexture("imgOutput", TextureBinding(environmentTextures.Environment, 0, 0));
		SkyBakeMaterial.SetParam("u_width", MaterialParam(mSettings.EnvironmentMapSize));
		SkyBakeMaterial.SetParam("u_height", MaterialParam(mSettings.EnvironmentMapSize));
		SkyBakeMaterial.SetParam("uTime", MaterialParam(parameters.Time));
		SkyBakeMaterial.SetParam("uBake", MaterialParam(int32_t(1)));
		SkyBakeMaterial.SetParam("uSunDir", MaterialParam(parameters.SunDirection));
		SkyBakeMaterial.SetParam("uOvercast", MaterialParam(parameters.Overcast));
		SkyBakeMaterial.SetParam("uDark", MaterialParam(parameters.Dark));
		SkyBakeMaterial.SetParam("uFlash", MaterialParam(parameters.Flash));

		Material ConvolutionMaterial = Material(PMREM_CONVOLUTION);
		Material PrefilterMaterial = Material(PMREM_PREFILTER);

		Graph graph;
		auto &pass = graph.AddPass("Generate Procedural Sky PMREM Maps", EPassType::OffScreen);

		pass.BeginPhase(EPhaseType::Compute);
		pass.UseTexture(environmentTextures.Environment, EImageUsage::ComputeStorageWrite, {0, 1, 0, 6});
		pass.Emplace<CmdBindMaterial>()(&SkyBakeMaterial);
		pass.Emplace<CmdDispatch>()(
			(mSettings.EnvironmentMapSize + 7) / 8, (mSettings.EnvironmentMapSize + 7) / 8, 1
		);
		pass.EndPhase();

		pass.BeginPhase(EPhaseType::Transfer);
		pass.Emplace<CmdGenerateMipMaps>()(environmentTextures.Environment->GetTextureID());
		pass.EndPhase();

		AddFilteredMaps(pass, environmentTextures, mSettings, ConvolutionMaterial, PrefilterMaterial);

		Renderer::Get().ExecuteGraph(graph);

		return environmentTextures;
	}

	PMREMResult PMREMGenerator::InitializeTextures()
	{
		PMREMResult environmentTextures = []() -> PMREMResult
		{
			FTextureCreateInfo cubeInfo{};
			cubeInfo.Format = EFormat::RGBA32F;
			cubeInfo.WrapMode = EWrapMode::CLAMP_TO_EDGE;
			cubeInfo.MinFilter = EMinFilter::LINEAR;
			cubeInfo.ArrayLayers = 6;
			cubeInfo.MipLevels = mSettings.PrefilterMipLevels;
			cubeInfo.DebugName = "EnvironmentCube";
			cubeInfo.Roles |= ETextureRole::ComputeWrite;
			auto Environment = CreateRef<TextureCube>(mSettings.EnvironmentMapSize, cubeInfo);

			FTextureCreateInfo convolutionInfo{};
			convolutionInfo.Format = EFormat::RGBA32F;
			convolutionInfo.WrapMode = EWrapMode::CLAMP_TO_EDGE;
			convolutionInfo.MinFilter = EMinFilter::LINEAR;
			convolutionInfo.Roles |= ETextureRole::ComputeWrite;
			convolutionInfo.DebugName = "Irradiance";
			auto Irradiance = CreateRef<TextureCube>(mSettings.IrradianceSize, convolutionInfo);

			FTextureCreateInfo preFilteredInfo{};
			preFilteredInfo.Format = EFormat::RGBA16F;
			preFilteredInfo.WrapMode = EWrapMode::CLAMP_TO_EDGE;
			preFilteredInfo.MinFilter = EMinFilter::MIPMAP_LINEAR;
			preFilteredInfo.MagFilter = EMagFilter::LINEAR;
			preFilteredInfo.MipLevels = mSettings.PrefilterMipLevels;
			preFilteredInfo.Roles |= ETextureRole::ComputeWrite;
			preFilteredInfo.DebugName = "PreFilterEnvironment";
			auto PreFilter = CreateRef<TextureCube>(mSettings.PrefilterMapSize, preFilteredInfo);

			return {.Environment = Environment, .Irradiance = Irradiance, .PreFilter = PreFilter};
		}();

		return environmentTextures;
	}

	Ref<Texture2D> BRDFLUTGenerator::GenerateBRDFLUTMap(uint32_t size)
	{
		Material material = Material(PMREM_BRDFLUT);

		FTextureCreateInfo brdfLUTInfo{};
		brdfLUTInfo.Format = EFormat::RG16F;
		brdfLUTInfo.WrapMode = EWrapMode::CLAMP_TO_EDGE;
		brdfLUTInfo.MagFilter = EMagFilter::NEAREST;
		brdfLUTInfo.MinFilter = EMinFilter::NEAREST;
		brdfLUTInfo.Roles |= ETextureRole::ComputeWrite;
		brdfLUTInfo.DebugName = "BRDFLUT Texture";

		auto brdfLUT = CreateRef<Texture2D>(glm::vec2{size, size}, brdfLUTInfo);

		material.SetTexture("brdfLutTexture", TextureBinding(brdfLUT));

		Graph graph;
		auto &pass = graph.AddPass("Generate BRDFLut", EPassType::OffScreen);
		pass.BeginPhase(EPhaseType::Compute);
		pass.UseTexture(brdfLUT, EImageUsage::ComputeStorageWrite);
		pass.Emplace<CmdBindMaterial>()(&material);
		pass.Emplace<CmdDispatch>()(size / 8, size / 8, 1);
		pass.EndPhase();
		Renderer::Get().ExecuteGraph(graph);

		return brdfLUT;
	}

} // namespace BHive
