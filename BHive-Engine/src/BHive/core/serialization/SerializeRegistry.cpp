#include "SerializeRegistry.h"
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace BHive
{
	namespace
	{
		using ArchiveSerializerMap = std::unordered_map<std::type_index, SerializeRegistry::SerializeFunction>;

		struct FSerializeRegistryState
		{
			std::mutex Mutex;
			std::unordered_map<std::type_index, ArchiveSerializerMap> Serializers;
		};

		FSerializeRegistryState &GetSerializeRegistryState()
		{
			static FSerializeRegistryState state;
			return state;
		}
	} // namespace

	void SerializeRegistry::Register(std::type_index objectType, std::type_index archiveType, SerializeFunction function)
	{
		auto &state = GetSerializeRegistryState();
		std::lock_guard<std::mutex> lock(state.Mutex);
		state.Serializers[archiveType].insert_or_assign(objectType, function);
	}

	void SerializeRegistry::Unregister(std::type_index objectType, std::type_index archiveType)
	{
		auto &state = GetSerializeRegistryState();
		std::lock_guard<std::mutex> lock(state.Mutex);
		auto archive = state.Serializers.find(archiveType);
		if (archive == state.Serializers.end())
			return;

		archive->second.erase(objectType);
		if (archive->second.empty())
			state.Serializers.erase(archive);
	}

	void SerializeRegistry::SerializeObject(void *object, std::type_index objectType, std::type_index archiveType, void *archive)
	{
		auto &state = GetSerializeRegistryState();
		SerializeFunction serializer = nullptr;
		{
			std::lock_guard<std::mutex> lock(state.Mutex);
			auto archiveSerializers = state.Serializers.find(archiveType);
			if (archiveSerializers == state.Serializers.end())
				throw std::runtime_error("No serializers registered for this archive type");

			auto registered = archiveSerializers->second.find(objectType);
			if (registered == archiveSerializers->second.end())
				throw std::runtime_error(std::string("No serializer registered for type ") + objectType.name());

			serializer = registered->second;
		}

		serializer(object, archive);
	}
} // namespace BHive
