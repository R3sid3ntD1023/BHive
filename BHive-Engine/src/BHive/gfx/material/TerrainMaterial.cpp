#include "TerrainMaterial.h"

namespace BHive
{
	TerrainMaterial::TerrainMaterial()
		: Material("TerrainMaterial.glsl")
	{
	}

	void TerrainMaterial::Save(cereal::BinaryOutputArchive &ar) const
	{
	}

	void TerrainMaterial::Load(cereal::BinaryInputArchive &ar)
	{
	}

	REFLECT(TerrainMaterial)
	{
		BEGIN_REFLECT(TerrainMaterial);
	}

	SkyMaterial::SkyMaterial()
		: Material("Sky.glsl")
	{
		SetParam("uBake", 0);
		SetProcedural(mProcedural);
		SetBakeParameters(mBakeParameters);
	}

	void SkyMaterial::SetProcedural(bool enabled)
	{
		if (enabled && !mProcedural)
			mBakeRequested = true;

		mProcedural = enabled;
		SetParam("uProcedural", static_cast<int32_t>(enabled));
	}

	void SkyMaterial::RequestBake()
	{
		if (mProcedural)
			mBakeRequested = true;
	}

	bool SkyMaterial::ConsumeBakeRequest()
	{
		const bool requested = mBakeRequested;
		mBakeRequested = false;
		return requested;
	}

	void SkyMaterial::SetBakeParameters(const FSkyBakeParameters &parameters)
	{
		mBakeParameters = parameters;
		SetParam("uSunDir", mBakeParameters.SunDirection);
		SetParam("uOvercast", mBakeParameters.Overcast);
		SetParam("uDark", mBakeParameters.Dark);
		SetParam("uFlash", mBakeParameters.Flash);
	}

	REFLECT(SkyMaterial)
	{
		BEGIN_REFLECT(SkyMaterial);
	}
} // namespace BHive