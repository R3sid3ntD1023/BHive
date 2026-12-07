#include "OceanMaterial.h"

namespace BHive
{
	REFLECT(OceanMaterial)
	{
		BEGIN_REFLECT(OceanMaterial) REFLECT_CONSTRUCTOR();
		rttr::type::register_wrapper_converter_for_base_classes<Ref<OceanMaterial>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::OceanMaterial)