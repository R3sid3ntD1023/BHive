#pragma once

#include "runtime/Component.h"
#include "core/UUID.h"

namespace BHive
{
	class GameObject;

	using ChildrenList = std::unordered_set<UUID>;

	struct BHIVE_API RelationshipComponent : public Component
	{
		RelationshipComponent() = default;

		template <typename Ar>
		void Serialize(Ar &ar);

		UUID Parent = NullID;
		ChildrenList Children;

		REFLECTABLEV(Component)
	};

	REFLECT_EXTERN(RelationshipComponent)
} // namespace BHive