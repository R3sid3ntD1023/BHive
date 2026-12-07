#pragma once

#include "core/Core.h"
#include "components/PhysicsComponent.h"
#include "core/delegates/EventDelegate.h"
#include "core/UUID.h"
#include "core/math/Transform.h"
#include "core/math/boundingbox/AABB.h"
#include "runtime/Component.h"
#include <entt/entt.hpp>

namespace BHive
{
	class World;

	DECLARE_EVENT(FOnDestroyed, GameObject *);

	using ComponentList = std::unordered_set<Component *>;

	class BHIVE_API GameObject : public ITickable
	{
	public:
		using TickableComponents = std::vector<ITickable *>;

		FOnDestroyedEvent OnDestroyedEvent;

		GameObject() = default;

		GameObject(World *world);

		GameObject(const std::string &name, World *world);

		GameObject(const GameObject &) = default;

		virtual ~GameObject() = default;

		virtual void Begin();

		virtual void Update(float dt);

		virtual void End();

		template <typename T, typename... TArgs>
		T *AddComponent(TArgs &&...args)
		{
			ASSERT(!HasComponent<T>())
			auto component = &GetRegistry().emplace<T>(mEntity, std::forward<TArgs>(args)...);
			AddComponent(component);
			return component;
		}

		template <typename T>
		T *EmplaceOrReplaceComponent(Component *component)
		{
			auto new_component = &GetRegistry().emplace_or_replace<T>(mEntity, *dynamic_cast<T *>(component));
			AddComponent(new_component);
			return new_component;
		}

		template <typename T>
		void RemoveComponent()
		{
			ASSERT(HasComponent<T>())

			T *component = GetComponent<T>();
			mComponents.erase(component);
			GetRegistry().remove<T>(mEntity);
		}

		template <typename T>
		T *GetComponent()
		{
			return &GetRegistry().get<T>(mEntity);
		}

		template <typename T>
		const T *GetComponent() const
		{
			return &GetRegistry().get<T>(mEntity);
		}

		template <typename T>
		bool HasComponent() const
		{
			return GetRegistry().any_of<T>(mEntity);
		}

		void SetName(const std::string &name);

		void SetLocalTransform(const FTransform &transform);

		void SetWorldTransform(const FTransform &transform);

		PhysicsComponent *GetPhysicsComponent();

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			if constexpr (Ar::is_loading::value)
			{
				size_t num_components = 0;
				ar(MAKE_NVP(num_components));

				for (size_t i = 0; i < num_components; i++)
				{
					rttr::type type = InvalidType;
					const auto typeName = std::string("ComponentType") + std::to_string(i);
					ar(MAKE_NVP(typeName.c_str(), type));

					Component *component = GetOrAddComponent(type);
					if (component)
					{
						const auto componentName = std::string("Component") + std::to_string(i);
						ar(MAKE_NVP(componentName.c_str(), *component));
						component->MarkDirty();
					}
				}
			}
			else
			{
				size_t num_components = mComponents.size();
				ar(MAKE_NVP(num_components));
				size_t i = 0;
				for (auto component : mComponents)
				{
					rttr::type type = component->get_type();
					const auto typeName = std::string("ComponentType") + std::to_string(i);
					const auto componentName = std::string("Component") + std::to_string(i);
					ar(MAKE_NVP(typeName.c_str(), type));
					ar(MAKE_NVP(componentName.c_str(), *component));
					i++;
				}
			}
		}

		void SetParent(GameObject *object);

		void AddChild(GameObject *object);

		void RemoveChild(GameObject *object);

		void RemoveFromParent();

		void Destroy();

		const UUID &GetID() const;

		const std::string &GetName() const;

		FTransform GetWorldTransform() const;

		FTransform &GetLocalTransform();

		const FTransform &GetLocalTransform() const;

		AABB GetBounds() const;

		const uint64_t GetGroup() const;

		bool IsInGroup(uint16_t group) const;

		bool IsPendingDestroy() const { return mIsPendingDestroy; }

		World *GetWorld() const { return mWorld; }

		Ref<GameObject> GetParent() const;

		std::unordered_set<Ref<GameObject>> GetChildren() const;

		bool HasChildren() const;

		const ComponentList &GetComponents() const { return mComponents; }

		ComponentList &GetComponents() { return mComponents; }

		operator entt::entity() const { return mEntity; }

		REFLECTABLEV(ITickable)

	private:
		void AddComponent(Component *component);

		Component *GetOrAddComponent(const rttr::type &type);

		entt::registry &GetRegistry();

		const entt::registry &GetRegistry() const;

	protected:
		World *mWorld = nullptr;

		entt::entity mEntity{entt::null};

		ComponentList mComponents;

		TickableComponents mTickableComponents;

		bool mIsPendingDestroy{false};
	};

	REFLECT_EXTERN(GameObject)

} // namespace BHive

#define ADD_COMPONENT_FUNCTION_NAME "AddComponent"
#define REMOVE_COMPONENT_FUNCTION_NAME "RemoveComponent"
#define HAS_COMPONENT_FUNCTION_NAME "HasComponent"
#define GET_COMPONENT_FUNCTION_NAME "GetComponent"
#define EMPLACE_OR_REPLACE_COMPONENT_FUNCTION_NAME "EmplaceOrReplaceComponent"

#define ADD_COMPONENT_FUNCTION() REFLECT_METHOD(ADD_COMPONENT_FUNCTION_NAME, &::BHive::GameObject::AddComponent<T>)
#define HAS_COMPONENT_FUNCTION() REFLECT_METHOD(HAS_COMPONENT_FUNCTION_NAME, &::BHive::GameObject::HasComponent<T>)
#define REMOVE_COMPONENT_FUNCTION() REFLECT_METHOD(REMOVE_COMPONENT_FUNCTION_NAME, &::BHive::GameObject::RemoveComponent<T>)
#define GET_COMPONENT_FUNCTION() REFLECT_METHOD(GET_COMPONENT_FUNCTION_NAME, rttr::select_const(&::BHive::GameObject::GetComponent<T>))
#define EMPLACE_OR_REPLACE_COMPONENT_FUNCTION() REFLECT_METHOD(EMPLACE_OR_REPLACE_COMPONENT_FUNCTION_NAME, &::BHive::GameObject::EmplaceOrReplaceComponent<T>)

#define COMPONENT_IMPL()        \
	ADD_COMPONENT_FUNCTION()    \
	HAS_COMPONENT_FUNCTION()    \
	REMOVE_COMPONENT_FUNCTION() \
	GET_COMPONENT_FUNCTION()    \
	EMPLACE_OR_REPLACE_COMPONENT_FUNCTION()