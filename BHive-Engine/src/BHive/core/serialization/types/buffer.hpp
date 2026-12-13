#pragma once

#include "core/Buffer.h"
#include <cereal/cereal.hpp>

namespace BHive
{
	template <typename T>
	void CEREAL_SAVE_FUNCTION_NAME(cereal::JSONOutputArchive &ar, const MemoryBlock<T> &buffer)
	{
		auto size = buffer.GetSize();
		ar(cereal::make_nvp("Size", size));
		ar.saveBinaryValue(buffer.GetData(), size * sizeof(T), "Data");
	}

	template <typename T>
	void CEREAL_LOAD_FUNCTION_NAME(cereal::JSONInputArchive &ar, MemoryBlock<T> &buffer)
	{
		size_t size = 0;
		ar(cereal::make_nvp("Size", size));
		if (size > 0)
		{
			buffer.Allocate(size);
			ar.loadBinaryValue(buffer.GetData(), size * sizeof(T), "Data");
		}
	}

	template <typename T>
	void CEREAL_SAVE_FUNCTION_NAME(cereal::BinaryOutputArchive &ar, const MemoryBlock<T> &buffer)
	{
		auto size = buffer.GetSize();
		ar(cereal::make_size_tag(size));
		ar(cereal::binary_data(buffer.GetData(), size * sizeof(T)));
	}

	template <typename T>
	void CEREAL_LOAD_FUNCTION_NAME(cereal::BinaryInputArchive &ar, MemoryBlock<T> &buffer)
	{
		size_t size = 0;
		ar(cereal::make_size_tag(size));
		if (size > 0)
		{
			buffer.Allocate(size);
			ar(cereal::binary_data(buffer.GetData(), size * sizeof(T)));
		}
	}

} // namespace BHive