#pragma once

#include "asset/Asset.h"
#include "core/Core.h"
#include "core/math/Transform.h"
#include "NoiseEvent.h"
#include "physics/HitResult.h"
#include "systems/NavigationSystem.h"
#include "runtime/GameObject.h"
#include <entt/entt.hpp>

namespace BHive
{
	class GameObject;
	class Texture2D;
	class Camera;
	class SceneRenderer;
	class Renderer;

	using ObjectIdentifier = std::pair<UUID, entt::entity>;
	using ObjectList = std::unordered_map<UUID, Ref<GameObject>>;
	using EnTTList = std::unordered_map<entt::entity, UUID>;
	using PendingDestroyQueue = std::queue<ObjectIdentifier>;

	class BHIVE_API World : public Asset
	{
	public:
		World();
		World(const World &world);
		~World();

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			Asset::SerializeBase(ar);
			if constexpr (Ar::is_loading::value)
			{
				size_t num_objects = 0;
				ar(MAKE_NVP(num_objects));
				for (size_t i = 0; i < num_objects; i++)
				{
					rttr::type obj_type = InvalidType;
					const auto typeName = std::string("ObjectType") + std::to_string(i);
					ar(MAKE_NVP(typeName.c_str(), obj_type));
					if (!obj_type)
						continue;

					auto obj = obj_type.create({this}).get_value<Ref<GameObject>>();
					if (!obj)
						continue;

					const auto objectName = std::string("Object") + std::to_string(i);
					ar(MAKE_NVP(objectName.c_str(), *obj));
					AddGameObject(obj);
				}
			}
			else
			{
				size_t num_objects = mObjects.size();
				ar(MAKE_NVP(num_objects));
				size_t i = 0;
				for (auto &[id, obj] : mObjects)
				{
					rttr::type obj_type = obj ? obj->get_type() : InvalidType;
					const auto typeName = std::string("ObjectType") + std::to_string(i);
					ar(MAKE_NVP(typeName.c_str(), obj_type));
					if (obj)
					{
						const auto objectName = std::string("Object") + std::to_string(i);
						ar(MAKE_NVP(objectName.c_str(), *obj));
					}
					i++;
				}
			}
		}

		void Begin();

		void Update(float dt);

		void Render(SceneRenderer &sceneRenderer, Renderer &renderer);

		void End();

		void SimulateBegin();

		void Simulate(float dt);

		void SimulateEnd();

		void SetPaused(bool paused);

		void Step(int32_t frames = 1);

		Ref<World> Copy() const;

		void Resize(uint32_t w, uint32_t h);

		template <typename T = GameObject>
		Ref<T> CreateGameObject(const std::string &name)
			requires(std::is_base_of_v<GameObject, T>)
		{
			auto object = CreateRef<T>(name, this);
			AddGameObject(object);
			return object;
		}

		Ref<GameObject> CreateGameObject(const rttr::type &type);

		void AddGameObject(const Ref<GameObject> &object);

		GameObject *DuplicateGameobject(GameObject *object);

		Ref<GameObject> GetGameObject(int32_t id) const;

		Ref<GameObject> GetGameObject(const UUID &id) const;

		const ObjectList &GetGameObjects() const { return mObjects; }

		void Destroy(const UUID &gameObjectID);

		bool RayCast(const glm::vec3 &start, const glm::vec3 &dir, float maxDistance, FHitResult &result, uint16_t categoryMasks = 65535U);

		uint64_t EmitNoise(const glm::vec3 &position, float radius, const UUID &source, float lifetime = 0.5f);

		const std::vector<NoiseEvent> &GetNoiseEvents() const { return mNoiseEvents; }

		bool IsRunning() const { return mIsRunning; }

		bool IsPaused() const { return mIsPaused; }

		entt::registry &GetRegistry() { return mRegistry; }

		const entt::registry &GetRegistry() const { return mRegistry; }

		NavigationSystem &GetNavigationSystem() { return mNavigationSystem; }

		REFLECTABLEV(Asset);

	protected:
		entt::registry mRegistry;
		ObjectList mObjects;
		EnTTList mEnttMap;
		PendingDestroyQueue mDestroyQueue;
		std::vector<NoiseEvent> mNoiseEvents;
		uint64_t mNextNoiseID = 1;

		bool mIsRunning = false;
		bool mIsPaused = false;
		int32_t mFrames = 1;

#pragma region SYSTEMS
		Ref<struct PhysicsSystem> mPhysicsSystem;
		Ref<struct RenderSystem> mRenderSystem;
		NavigationSystem mNavigationSystem;
#pragma endregion

		friend class GameObject;
	};

	REFLECT_EXTERN(World)
} // namespace BHive