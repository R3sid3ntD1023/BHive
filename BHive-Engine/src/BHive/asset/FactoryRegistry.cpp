#include "FactoryRegistry.h"
#include "factories/AudioFactory.h"
#include "factories/SpriteFactory.h"
#include "factories/TextureFactory.h"
#include "factories/IMeshFactory.h"
#include "asset/factories/AnimGraphFactory.h"
#include "asset/factories/FlipBookFactory.h"
#include "asset/factories/InputContextFactory.h"
#include "asset/factories/MaterialFactory.h"
#include "asset/factories/PhysicsMaterialFactory.h"
#include "asset/factories/PrefabFactory.h"
#include "asset/factories/SpriteSheetFactory.h"
#include "asset/factories/WorldFactory.h"

namespace BHive
{
	FactoryRegistry::FactoryRegistry()
	{
		Register(Register<AudioFactory>(), {".ogg", ".wav"});
		Register(Register<TextureFactory>(), {".png", ".jpg", ".jpeg"});
		Register(Register<SpriteFactory>(), {".sprite"});
		Register(Register<MeshFactory>(), {".glb", ".gltf", ".fbx", ".obj"});
		Register<AnimGraphFactory>();
		Register<FlipBookFactory>();
		Register<InputContextFactory>();
		Register<StandardMaterialFactory>();
		Register<LambertMaterialFactory>();
		Register<EmissiveMaterialFactory>();
		Register<PhysicsMaterialFactory>();
		Register<PrefabFactory>();
		Register<SpriteSheetFactory>();
		Register<WorldFactory>();
	}

	void FactoryRegistry::Register(Factory *factory, std::initializer_list<std::string> exts)
	{
		for (auto &ext : exts)
		{
			mExtensionMap.emplace(ext, factory);
		}
	}

	Factory *FactoryRegistry::Find(const rttr::type &type) const
	{
		if (mTypeMap.contains(type.get_id()))
		{
			return mTypeMap.at(type.get_id());
		}

		return nullptr;
	}

	Factory *FactoryRegistry::Find(std::string_view ext) const
	{
		if (mExtensionMap.contains(ext.data()))
		{
			return mExtensionMap.at(ext.data());
		}

		return nullptr;
	}
} // namespace BHive
