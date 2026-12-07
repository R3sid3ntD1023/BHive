#include "PhysicsMaterial.h"

namespace BHive
{
	template <typename Ar>
	void PhysicsMaterial::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(MAKE_NVP(FrictionCoefficient), MAKE_NVP(Bounciness), MAKE_NVP(MassDensity), MAKE_NVP(Damping));
	}

	REFLECT(PhysicsMaterial)
	{
		BEGIN_REFLECT(PhysicsMaterial)
		REFLECT_CONSTRUCTOR()
		REFLECT_PROPERTY(FrictionCoefficient) REFLECT_PROPERTY(Bounciness) REFLECT_PROPERTY(MassDensity) REFLECT_PROPERTY(Damping);
		rttr::type::register_wrapper_converter_for_base_classes<Ref<PhysicsMaterial>>();
	}

} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::PhysicsMaterial)
