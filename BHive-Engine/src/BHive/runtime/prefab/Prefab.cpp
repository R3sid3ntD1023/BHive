#include "Prefab.h"
#include "runtime/GameObject.h"
#include "runtime/World.h"

namespace BHive
{
	Prefab::Prefab()
	{
		mInstance = CreateRef<World>();
	}

	template <typename Ar>
	void Prefab::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(cereal::make_nvp("Instance", *mInstance));
	}

	REFLECT(Prefab)
	{
		BEGIN_REFLECT(Prefab)
		REFLECT_CONSTRUCTOR()
		REFLECT_PROPERTY("Instance", mInstance);
	}

} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::Prefab)