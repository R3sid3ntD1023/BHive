#pragma once

#include "core/Core.h"
#include "TBlackBoardKey.h"

namespace BHive
{
	class BHIVE_API BlackBoard
	{
	public:
		/* data */
		using Keys = std::unordered_map<std::string, Ref<BlackBoardKey>>;

	public:
		BlackBoard() = default;
		virtual ~BlackBoard() = default;

		bool AddKey(const std::string &name, const Ref<BlackBoardKey> &key);

		void RemoveKey(const std::string &name);

		Ref<BlackBoardKey> GetKey(const std::string &name) const;

		const Keys &GetKeys() const { return mKeys; }

		Keys &GetKeys() { return mKeys; }

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			if constexpr (Ar::is_loading::value)
			{
				size_t size = 0;
				ar(MAKE_NVP(size));
				for (size_t i = 0; i < size; i++)
				{
					std::string name;
					rttr::type key_type = InvalidType;
					ar(MAKE_NVP(name), MAKE_NVP(key_type));
					if (auto key = key_type.create().get_value<Ref<BlackBoardKey>>())
						AddKey(name, key);
				}
			}
			else
			{
				size_t size = mKeys.size();
				ar(MAKE_NVP(size));
				for (auto &[name, key] : mKeys)
				{
					rttr::type key_type = key->get_type();
					ar(MAKE_NVP(name), MAKE_NVP(key_type));
				}
			}
		}

		REFLECTABLEV()

	private:
		Keys mKeys;
	};

	REFLECT_EXTERN(BlackBoard)

} // namespace BHive
