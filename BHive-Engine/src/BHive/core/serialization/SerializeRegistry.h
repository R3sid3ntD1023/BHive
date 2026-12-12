#pragma once

#include "core/CoreAPI.h"
#include <typeindex>
#include <type_traits>

namespace BHive
{
	class BHIVE_API SerializeRegistry
	{
	public:
		using SerializeFunction = void (*)(void *, void *);

		static void Register(std::type_index objectType, std::type_index archiveType, SerializeFunction function);

		static void Unregister(std::type_index objectType, std::type_index archiveType);

		template <typename T, typename Archive>
		static void Serialize(T &object, Archive &archive)
		{
			void *objectPointer = &object;
			if constexpr (std::is_polymorphic_v<T>)
				objectPointer = dynamic_cast<void *>(&object);

			SerializeObject(objectPointer, typeid(object), typeid(Archive), &archive);
		}

	private:
		static void SerializeObject(void *object, std::type_index objectType, std::type_index archiveType, void *archive);
	};

	struct SerializeMemberFunction
	{
		template <typename T, typename Archive>
		static void Invoke(T &object, Archive &archive)
		{
			object.Serialize(archive);
		}
	};

	struct SerializeBaseMemberFunction
	{
		template <typename T, typename Archive>
		static void Invoke(T &object, Archive &archive)
		{
			object.SerializeBase(archive);
		}
	};

	template <typename T, typename Archive, typename Function>
	class SerializeRegistration
	{
	public:
		SerializeRegistration()
		{
			SerializeRegistry::Register(
				typeid(T), typeid(Archive), [](void *object, void *archive) { Function::template Invoke<T, Archive>(*static_cast<T *>(object), *static_cast<Archive *>(archive)); }
			);
		}

		~SerializeRegistration() { SerializeRegistry::Unregister(typeid(T), typeid(Archive)); }

		SerializeRegistration(const SerializeRegistration &) = delete;
		SerializeRegistration &operator=(const SerializeRegistration &) = delete;
	};
} // namespace BHive

#define BHIVE_SERIALIZER_NAME_IMPL(Name, Id) Name##Id
#define BHIVE_SERIALIZER_NAME(Name, Id) BHIVE_SERIALIZER_NAME_IMPL(Name, Id)

#define BHIVE_REGISTER_SERIALIZER_IMPL(Type, Function, Id)                                                                                      \
	namespace                                                                                                                                   \
	{                                                                                                                                           \
		::BHive::SerializeRegistration<Type, cereal::BinaryOutputArchive, ::BHive::Function> BHIVE_SERIALIZER_NAME(BinaryOutputSerializer, Id); \
		::BHive::SerializeRegistration<Type, cereal::BinaryInputArchive, ::BHive::Function> BHIVE_SERIALIZER_NAME(BinaryInputSerializer, Id);   \
		::BHive::SerializeRegistration<Type, cereal::JSONOutputArchive, ::BHive::Function> BHIVE_SERIALIZER_NAME(JSONOutputSerializer, Id);     \
		::BHive::SerializeRegistration<Type, cereal::JSONInputArchive, ::BHive::Function> BHIVE_SERIALIZER_NAME(JSONInputSerializer, Id);       \
	}

#define REGISTER_SERIALIZER(Type) BHIVE_REGISTER_SERIALIZER_IMPL(Type, SerializeMemberFunction, __LINE__)
