#include "Sprite.h"
#include "gfx/Texture.h"

namespace BHive
{
	Sprite::Sprite(const Sprite &other)
		: mSource(other.mSource),
		  mCoords(other.mCoords),
		  mMin(other.mMin),
		  mMax(other.mMax)
	{
	}

	Sprite::Sprite(AssetHandle<Texture2D> texture, const FSpriteGenerator &generator)
		: mSource(texture),
		  mGenerator(generator)

	{
		CalculateMinMax(generator);
		Initialize();
	}

	Sprite::Sprite(AssetHandle<Texture2D> texture, const glm::vec2 &min, const glm::vec2 &max)
		: mSource(texture),
		  mMin(min),
		  mMax(max)

	{
		Initialize();
	}

	void Sprite::SetCoords(const glm::vec2 &min, const glm::vec2 &max)
	{
		mMin = min;
		mMax = max;
		Initialize();
	}

	template <typename Ar>
	void Sprite::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(MAKE_NVP(mSource), MAKE_NVP(mMin), MAKE_NVP(mMax), MAKE_NVP(mGenerator));
		if constexpr (Ar::is_loading::value)
			Initialize();
	}

	void Sprite::SetFromGenerator(const FSpriteGenerator &generator)
	{
		mGenerator = generator;

		if (!mSource)
			return;

		CalculateMinMax(generator);
		Initialize();
	}

	void Sprite::CalculateMinMax(const FSpriteGenerator &generator)
	{
		ASSERT(mSource, "Source texture is null!");

		auto texture = mSource;
		glm::vec2 texture_size = texture->GetSize();
		mMin = (generator.Coordinates * generator.CellSize) / texture_size;
		mMax = ((generator.Coordinates + generator.Size) * generator.CellSize) / texture_size;
	}

	void Sprite::Initialize()
	{
		mCoords[0] = mMin;
		mCoords[1] = {mMax.x, mMin.y};
		mCoords[2] = mMax;
		mCoords[3] = {mMin.x, mMax.y};
	}

	REFLECT(Sprite)
	{
		{
			BEGIN_REFLECT(FSpriteGenerator)
			REFLECT_PROPERTY(Coordinates) REFLECT_PROPERTY(CellSize) REFLECT_PROPERTY(Size);
		}
		{
			BEGIN_REFLECT(Sprite)
			REFLECT_CONSTRUCTOR()
			REFLECT_PROPERTY("Generator", GetGenerator, SetFromGenerator) REFLECT_PROPERTY("Source", mSource);
		}

		rttr::type::register_wrapper_converter_for_base_classes<Ref<Sprite>>();
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::Sprite)