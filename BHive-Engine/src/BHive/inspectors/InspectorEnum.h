#pragma once

#include "Inspector.h"

namespace BHive
{
	struct Inspector_Enum : public Inspector
	{

		INSPECTOR_BODY()

		REFLECTABLEV(Inspector)
	};

	struct Inspector_EnumAsByte : public Inspector_Enum
	{

		INSPECTOR_BODY()

		REFLECTABLEV(Inspector_Enum)
	};

	REFLECT_EXTERN(Inspector_Enum)
	REFLECT_EXTERN(Inspector_EnumAsByte)
} // namespace BHive
