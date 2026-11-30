#pragma once

#include "core/Core.h"

namespace BHive
{
	// A simple key-value store for AI data, using std::any to hold values of any type.
	class BHIVE_API Blackboard
	{
	public:
		void Add(std::string_view key) { data[std::string(key)].reset(); }

		template <typename T>
		void Set(std::string_view key, const T &value)
		{
			if (data.contains(std::string(key)))
				data[std::string(key)] = std::any(value);
			else
				throw std::runtime_error("Key not found");
		}

		void Clear(std::string_view key)
		{
			if (data.contains(std::string(key)))
				data[std::string(key)].reset();
		}

		template <typename T>
		T &Get(std::string_view key)
		{
			if (Has<T>(key) && data.at(std::string(key)).has_value())
			{
				return std::any_cast<T &>(data.at(std::string(key)).value());
			}
			throw std::runtime_error("Key not found or type mismatch");
		}

		template <typename T>
		const T &Get(std::string_view key) const
		{
			if (Has<T>(key) && data.at(std::string(key)).has_value())
			{
				return std::any_cast<const T &>(data.at(std::string(key)).value());
			}
			throw std::runtime_error("Key not found or type mismatch");
		}

		bool IsSet(std::string_view key) const { return data.contains(std::string(key)) && data.at(std::string(key)).has_value(); }

		template <typename T>
		bool Has(std::string_view key) const
		{
			return data.contains(std::string(key));
		}

		void Remove(std::string_view key) { data.erase(std::string(key)); }

	private:
		std::unordered_map<std::string, std::optional<std::any>> data;
	};
} // namespace BHive