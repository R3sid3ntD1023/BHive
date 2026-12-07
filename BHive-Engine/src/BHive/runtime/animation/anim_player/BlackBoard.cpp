#include "BlackBoard.h"

namespace BHive
{
	void BlackBoard::RemoveKey(const std::string &name)
	{
		ASSERT(mKeys.contains(name));

		mKeys.erase(name);
	}

	bool BlackBoard::AddKey(const std::string &name, const Ref<BlackBoardKey> &key)
	{
		if (mKeys.contains(name))
			return false;

		mKeys.emplace(name, key);
		return true;
	}

	Ref<BlackBoardKey> BlackBoard::GetKey(const std::string &name) const
	{
		if (mKeys.contains(name))
			return mKeys.at(name);

		return nullptr;
	}

	REFLECT(BlackBoard)
	{
		BEGIN_REFLECT(BlackBoard)
		REFLECT_PROPERTY("Keys", mKeys);
	}

} // namespace BHive
