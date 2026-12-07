#include "InputComponent.h"
#include "runtime/GameObject.h"

namespace BHive
{
	void InputComponent::CreateInstance()
	{
		if (Context)
			mContextInstance = Context->CreateInstance();
	}

	void InputComponent::DestroyInstance()
	{
		mContextInstance = nullptr;
	}

	void InputComponent::Begin()
	{
		CreateInstance();
	}

	void InputComponent::Update(float)
	{
		if (mContextInstance)
			mContextInstance->process();
	}

	void InputComponent::End()
	{
		DestroyInstance();
	}

	template <typename Ar>
	void InputComponent::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(Context));
	}

	REFLECT(InputComponent)
	{
		BEGIN_REFLECT(InputComponent)(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Context) COMPONENT_IMPL();
	}
} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::InputComponent)