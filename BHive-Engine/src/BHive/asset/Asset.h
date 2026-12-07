#pragma once

#include "AssetHandle.h"
#include "core/Core.h"
#include "core/UUID.h"
#include "core/serialization/SerializeRegistry.h"

namespace BHive
{
	class BHIVE_API Asset
	{
	public:
		Asset() = default;

		virtual ~Asset() = default;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			SerializeRegistry::Serialize(*this, ar);
		}

		template <typename Ar>
		void SerializeBase(Ar &ar)
		{
			ar(MAKE_NVP(mHandle));
		}

		const UUID &GetHandle() const { return mHandle; }

		[[deprecated("use handle directly")]] static UUID GetHandle(const Ref<Asset> &asset) { return asset ? asset->GetHandle() : NullID; }

		REFLECTABLEV()

	private:
		UUID mHandle;

		friend class EditorAssetManager;
	};

	REFLECT_EXTERN(Asset)

} // namespace BHive

#define REGISTER_ASSET_SERIALIZER(Type) REGISTER_SERIALIZER(Type)
#define REGISTER_ASSET_BASE_SERIALIZER(Type) BHIVE_REGISTER_SERIALIZER_IMPL(Type, SerializeBaseMemberFunction, __LINE__)
