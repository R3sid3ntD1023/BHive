#include "TerrainMaterial.h"

namespace BHive
{
	TerrainMaterial::TerrainMaterial()
		: Material("TerrainMaterial.glsl")
	{
	}

	REFLECT(TerrainMaterial)
	{
		BEGIN_REFLECT(TerrainMaterial) REFLECT_CONSTRUCTOR();
		rttr::type::register_wrapper_converter_for_base_classes<Ref<TerrainMaterial>>();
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
		BEGIN_REFLECT(SkyMaterial) REFLECT_CONSTRUCTOR()(CONSTRUCTOR_POLICY_SHARED);
		rttr::type::register_wrapper_converter_for_base_classes<Ref<SkyMaterial>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::TerrainMaterial)
REGISTER_ASSET_SERIALIZER(BHive::SkyMaterial)