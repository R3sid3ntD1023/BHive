#include "Asset.h"

namespace BHive
{
	REFLECT(Asset)
	{
		BEGIN_REFLECT(Asset);
	}

} // namespace BHive

REGISTER_ASSET_BASE_SERIALIZER(BHive::Asset)
