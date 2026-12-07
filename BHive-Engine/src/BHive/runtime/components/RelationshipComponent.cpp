#include "runtime/GameObject.h"
#include "RelationshipComponent.h"

namespace BHive
{
	template <typename Ar>
	void RelationshipComponent::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(Parent), MAKE_NVP(Children));
	}

	REFLECT(RelationshipComponent)
	{
		BEGIN_REFLECT(RelationshipComponent)
		REFLECT_PROPERTY_READ_ONLY("Parent", Parent) REFLECT_PROPERTY_READ_ONLY("Children", Children) COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::RelationshipComponent)