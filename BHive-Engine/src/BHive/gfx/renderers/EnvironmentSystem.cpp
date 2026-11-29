#include "EnvironmentSystem.h"
#include "Renderer.h"
#include "RenderGraphScheduler.h"

namespace BHive
{
	EnvironmentSystem::EnvironmentSystem()
	{
		PMREMGenerator::Initialize();
		mBRDFLut = BRDFLUTGenerator::GenerateBRDFLUTMap();
	}

	void EnvironmentSystem::SetHDR(Ref<Texture2D> hdr)
	{
		if (mHDR == hdr && !mUseProceduralSky)
			return;

		mHDR = std::move(hdr);
		mUseProceduralSky = false;
		mDirty = static_cast<bool>(mHDR);
	}

	void EnvironmentSystem::SetProceduralSky(const FSkyBakeParameters &parameters)
	{
		mSkyParameters = parameters;
		mUseProceduralSky = true;
		mDirty = true;
	}

	void EnvironmentSystem::UseHDR()
	{
		if (!mUseProceduralSky)
			return;

		mUseProceduralSky = false;
		mDirty = static_cast<bool>(mHDR);
	}

	bool EnvironmentSystem::Update()
	{
		if (!mDirty)
			return false;

		if (mUseProceduralSky)
			mMaps = PMREMGenerator::GenerateEnvironmentMaps(mSkyParameters);
		else if (mHDR)
			mMaps = PMREMGenerator::GenerateEnvironmentMaps(mHDR);
		else
		{
			mDirty = false;
			return false;
		}

		mDirty = false;
		return true;
	}
} // namespace BHive