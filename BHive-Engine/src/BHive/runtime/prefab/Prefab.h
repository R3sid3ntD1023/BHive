#pragma once

#include "asset/Asset.h"

namespace BHive
{
	class World;

	class BHIVE_API Prefab : public Asset
	{
	public:
		Prefab();

		const Ref<World> &GetInstance() const { return mInstance; }

		template <typename Ar>
		void Serialize(Ar &ar);

		REFLECTABLEV(Asset)

	private:
		Ref<World> mInstance;
	};

	REFLECT_EXTERN(Prefab)

} // namespace BHive