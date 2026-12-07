#include "BackendMaterial.h"
#include "gfx/RenderCommand.h"
#include "core/utils/Hash.h"
#include "gfx/ShaderManager.h"

namespace BHive
{

	MaterialBackend::MaterialBackend(const std::string &shaderProgramName)
		: mShaderProgramName(shaderProgramName)
	{
		Initialize(shaderProgramName);
	}

	void MaterialBackend::Initialize(const std::string &shaderProgramName)
	{
		mShaderProgram = ShaderManager::Get(shaderProgramName);
		if (!mShaderProgram)
		{
			LOG_ERROR("MaterialBackend::Initialize() failed to load shader {}", shaderProgramName);
			return;
		}

		mShaderTemplate = &mShaderProgram.As<Shader>()->GetTemplate();

		// init set manager

		if (auto set = mShaderTemplate->FindSet(ERenderingSets::MATERIAL))
		{

			for (auto &binding : set->Bindings)
			{
				if (IsBuffer(binding.Type))
				{
					BufferBinding bufferBinding{};
					const auto debugName = mShaderProgramName + " material buffer " + std::to_string(binding.Binding);
					bufferBinding.Buffer = BufferFactory::Create(binding.Size, BufferTypeFromResource(binding.Type), EBufferLifetime::Dynamic, nullptr, debugName.c_str());
					mBufferBindings[binding.Binding] = bufferBinding;
				}

				else if (IsTexture(binding.Type))
				{
					TextureBinding textureBinding{};
					mTextureBindings[binding.Binding] = textureBinding;
				}
			}
		}

		mPushConstantData.resize(mShaderTemplate->TotalPushConstantSize, std::byte(0));
	}

	bool MaterialBackend::SetTexture(uint64_t hash, const TextureBinding &texture)
	{
		if (!mShaderTemplate)
			return false;

		if (auto binding = mShaderTemplate->FindBinding(hash))
		{
			mTextureBindings[binding->Binding] = texture;
			return true;
		}

		return false;
	}

	bool MaterialBackend::SetParam(uint64_t hash, const MaterialParam &param)
	{
		if (!mShaderTemplate)
			return false;

		if (auto u = mShaderTemplate->FindPushConstant(hash))
		{
			memcpy(mPushConstantData.data() + u->Offset, param.Data.data(), param.Size);
			return true;
		}

		if (auto binding = mShaderTemplate->FindBinding(hash))
		{
			mBufferBindings[binding->Binding].Buffer.As<BufferBase>()->SetData(param.Data.data(), param.Size);

			return true;
		}

		return false;
	}

	MaterialSnapshot MaterialBackend::CreateSnapshot() const
	{
		MaterialSnapshot snapshot{};

		snapshot.Buffers = mBufferBindings;
		snapshot.PushConstantData = mPushConstantData;
		snapshot.Textures = mTextureBindings;
		snapshot.Shader = mShaderProgram;
		return snapshot;
	}

	void MaterialBackend::SetTexture(const std::string &name, const TextureBinding &texture)
	{
		if (!mShaderTemplate)
		{
			LOG_ERROR("Cannot set texture '{}' because shader '{}' is unavailable", name, mShaderProgramName);
			return;
		}

		auto hash = utils::ComputeHash(name);
		if (SetTexture(hash, texture))
			return;

		LOG_ERROR("Texture '{}' not found in shader", name);
	}

	void MaterialBackend::SetParam(const std::string &name, const MaterialParam &value)
	{
		if (!mShaderTemplate)
		{
			LOG_ERROR("Cannot set uniform '{}' because shader '{}' is unavailable", name, mShaderProgramName);
			return;
		}

		auto hash = utils::ComputeHash(name);
		if (SetParam(hash, value))
			return;

		LOG_ERROR("Uniform '{}' not found in shader", name);
	}
} // namespace BHive