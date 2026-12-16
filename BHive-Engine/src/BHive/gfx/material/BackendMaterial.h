#pragma once

#include "MaterialSnapshot.h"
#include "asset/Asset.h"
#include "core/Core.h"
#include "gfx/Enumerations.h"

namespace BHive
{
	struct MaterialParam
	{
		std::vector<std::byte> Data;
		size_t Size = 0;

		MaterialParam() = default;

		explicit MaterialParam(size_t size)
			: Data(size),
			  Size(size)
		{
		}

		template <typename T>
		explicit MaterialParam(const T &value)
		{
			Size = sizeof(T);
			Data.resize(Size);
			memcpy(Data.data(), &value, Size);
		}

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(Data), MAKE_NVP(Size));
		}
	};

	struct ShaderTemplate;

	class BHIVE_API MaterialBackend
	{
	public:
		MaterialBackend() = default;

		MaterialBackend(const std::string &shaderProgramName);

		void SetTexture(const std::string &name, const TextureBinding &texture);

		virtual bool SetTexture(uint64_t hash, const TextureBinding &texture);

		void SetParam(const std::string &name, const MaterialParam &value);

		virtual bool SetParam(uint64_t hash, const MaterialParam &value);

		virtual MaterialSnapshot CreateSnapshot() const;

		virtual MaterialSnapshot CreateSnapshot(EShaderMeshType meshType) const { return CreateSnapshot(); }

		void SetFlags(EMaterialFlags flags) { mFlags = flags; };

	private:
		void Initialize(const std::string &shader);

	private:
		EMaterialFlags mFlags = EMaterialFlags::None;

		std::string mShaderProgramName;

		ShaderPtr mShaderProgram;

		const ShaderTemplate *mShaderTemplate = nullptr;

		std::vector<std::byte> mPushConstantData;

		std::unordered_map<uint32_t, BufferBinding> mBufferBindings;

		std::unordered_map<uint32_t, TextureBinding> mTextureBindings;
	};

	class BHIVE_API IMaterial
	{
	public:
		virtual ~IMaterial() = default;

		virtual IMaterial &SetTexture(const std::string &name, const TextureBinding &texture) & = 0;
		virtual IMaterial &SetTexture(const std::string &name, const TextureBinding &texture) && = delete;

		virtual IMaterial &SetParam(const std::string &name, const MaterialParam &value) & = 0;
		virtual IMaterial &SetParam(const std::string &name, const MaterialParam &value) && = delete;

		virtual MaterialSnapshot CreateSnapshot() const = 0;
		virtual MaterialSnapshot CreateSnapshot(EShaderMeshType meshType) const { return CreateSnapshot(); }

		void SetFlags(EMaterialFlags flags) { mFlags = flags; };

	protected:
		EMaterialFlags mFlags = EMaterialFlags::None;
	};
} // namespace BHive