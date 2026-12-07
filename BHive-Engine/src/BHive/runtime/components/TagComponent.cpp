#include "runtime/GameObject.h"
#include "TagComponent.h"

namespace BHive
{
	REFLECT(TagComponent)
	{
		BEGIN_REFLECT(TagComponent)
		REFLECT_PROPERTY_READ_ONLY("ID", mID) REFLECT_PROPERTY(Name) REFLECT_PROPERTY(Group) COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::TagComponent)