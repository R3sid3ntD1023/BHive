#include "RegistryManager.h"
#include "ResourceRegistry.h"
#include "gfx/Buffers.h"
#include "gfx/Framebuffer.h"
#include "gfx/Pipeline.h"
#include "gfx/ResourceSet.h"
#include "gfx/Texture.h"
#include "gfx/animation/SkeletalAnimation.h"
#include "gfx/animation/Skeleton.h"
#include "gfx/font/Font.h"
#include "gfx/material/BackendMaterial.h"
#include "gfx/mesh/BaseMesh.h"
#include "gfx/shader/Shader.h"
#include "gfx/sprite/Sprite.h"

namespace BHive
{
	void ResourceRegistriesManager::Init()
	{
		RegisterRegistry<Texture>();
		RegisterRegistry<IMaterial>();
		RegisterRegistry<Sprite>();
		RegisterRegistry<BaseMesh>();
		RegisterRegistry<Font>();
		RegisterRegistry<Framebuffer>();
		RegisterRegistry<BufferBase>();
		RegisterRegistry<VertexBuffer>();
		RegisterRegistry<IndexBuffer>();
		RegisterRegistry<VertexArray>();
		RegisterRegistry<Pipeline>();
		RegisterRegistry<Shader>();
		RegisterRegistry<ResourceSet>();
		RegisterRegistry<Skeleton>();
		RegisterRegistry<SkeletalAnimation>();
	}

	void ResourceRegistriesManager::Shutdown()
	{

		UnRegisterRegistry<Texture>();
		UnRegisterRegistry<IMaterial>();
		UnRegisterRegistry<Sprite>();
		UnRegisterRegistry<BaseMesh>();
		UnRegisterRegistry<Font>();
		UnRegisterRegistry<Framebuffer>();
		UnRegisterRegistry<BufferBase>();
		UnRegisterRegistry<VertexBuffer>();
		UnRegisterRegistry<IndexBuffer>();
		UnRegisterRegistry<VertexArray>();
		UnRegisterRegistry<Pipeline>();
		UnRegisterRegistry<Shader>();
		UnRegisterRegistry<ResourceSet>();
		UnRegisterRegistry<Skeleton>();
		UnRegisterRegistry<SkeletalAnimation>();

		Registries.clear();
	}

	IResourceRegistry *ResourceRegistriesManager::GetRegistry(uint32_t type)
	{
		auto it = Registries.find(type);
		if (it == Registries.end())
		{
			ASSERT(false, "Registry not found for type {}", type);
			return nullptr;
		}

		return it->second;
	}
} // namespace BHive