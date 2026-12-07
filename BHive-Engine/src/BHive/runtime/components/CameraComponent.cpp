#include "CameraComponent.h"
#include "gfx/renderers/SceneRenderer.h"
#include "runtime/GameObject.h"

namespace BHive
{

	template <typename Ar>
	void CameraComponent::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(Camera), MAKE_NVP(IsPrimary));
		if constexpr (Ar::is_loading::value)
			MarkDirty();
	}

	void CameraComponent::SubmitCamera(SceneRenderer &sceneRenderer) const
	{
		const auto view = GetWorldTransform().Inverse().ToMat4();
		sceneRenderer.SetCamera(Camera.GetProjection(), view);
	}

	REFLECT(CameraComponent)
	{
		BEGIN_REFLECT(CameraComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Camera) REFLECT_PROPERTY(IsPrimary) COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::CameraComponent)