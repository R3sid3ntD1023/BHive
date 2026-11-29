#pragma once

#include "PMREMGenerator.h"

namespace BHive
{
	class EnvironmentSystem
	{
	public:
		EnvironmentSystem();

		void SetHDR(Ref<Texture2D> hdr);

		void SetProceduralSky(const FSkyBakeParameters &parameters);

		void UseHDR();

		bool Update();

		const PMREMResult &GetCurrentMaps() const { return mMaps; }

		Ref<Texture2D> GetBRDFLUT() const { return mBRDFLut; }

	private:
		Ref<Texture2D> mHDR;
		FSkyBakeParameters mSkyParameters{};
		PMREMResult mMaps;
		Ref<Texture2D> mBRDFLut;
		bool mUseProceduralSky = false;
		bool mDirty = false;
	};
} // namespace BHive