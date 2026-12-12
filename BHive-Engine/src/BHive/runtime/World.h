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
		struct SerializedData
		{
			World *WorldInstance = nullptr;
			rttr::type Type = InvalidType;
			Ref<GameObject> Obj;

			template <typename Ar>
			void Serialize(Ar &ar)
			{
				ar(MAKE_NVP("Type", Type));

				if (Ar::is_loading::value)
				{
					if (Type && WorldInstance)
						Obj = Type.create({WorldInstance}).convert<Ref<GameObject>>();
				}

				if (!Obj)
					return;

				Obj->Serialize(ar);
			}
		};

		struct SerializedObjectList
		{
			World *WorldInstance = nullptr;
			ObjectList &Objects;
			std::vector<Ref<GameObject>> LoadedObjects;

			template <typename Ar>
			void Serialize(Ar &ar)
			{
				size_t count = Ar::is_loading::value ? 0 : Objects.size();
				ar(cereal::make_size_tag(count));

				if constexpr (Ar::is_loading::value)
				{
					for (size_t i = 0; i < count; ++i)
					{
						SerializedData data{WorldInstance};
						ar(data);
						if (data.Obj)
							LoadedObjects.push_back(data.Obj);
					}
				}
				else
				{
					for (auto &[id, object] : Objects)
					{
						SerializedData data{WorldInstance};
						data.Type = object->get_type();
						data.Obj = object;
						ar(data);
					}
				}
			}
		};

	public:
		World();
		World(const World &world);
		~World();

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			Asset::SerializeBase(ar);

			SerializedObjectList objects{this, mObjects};
			ar(MAKE_NVP("Objects", objects));

			if constexpr (Ar::is_loading::value)
			{
				for (const auto &object : objects.LoadedObjects)
					AddGameObject(object);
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