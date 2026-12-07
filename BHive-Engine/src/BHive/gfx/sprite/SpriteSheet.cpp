#include "SpriteSheet.h"
#include "Sprite.h"
#include "gfx/Texture.h"
#include "gfx/factories/SpriteFactory.h"

namespace BHive
{

	SpriteSheet::SpriteSheet(AssetHandle<Texture2D> source, const FSpriteSheetGrid &grid)
		: mSource(source),
		  mGrid(grid)
	{
		CreateSprites();
	}

	void SpriteSheet::CreateSprites()
	{
		if (!mSource)
			return;

		mSprites.clear();

		for (uint32_t c = 0; c < mGrid.Columns; c++)
		{
			for (uint32_t r = 0; r < mGrid.Rows; r++)
			{
				FSpriteGenerator generator{{c, r}, mGrid.CellSize, {1, 1}};
				// SpritePtr sprite = SpriteFactory::Create(mSource, generator);
				// mSprites.emplace_back(sprite);
			}
		}
	}

	void SpriteSheet::SetSource(AssetHandle<Texture2D> source)
	{
		mSource = source;
		CreateSprites();
	}

	void SpriteSheet::SetGrid(const FSpriteSheetGrid &grid)
	{
		mGrid = grid;
		CreateSprites();
	}

	template <typename Ar>
	void SpriteSheet::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(MAKE_NVP(mSource), MAKE_NVP(mGrid), MAKE_NVP(mSprites));
		if constexpr (Ar::is_loading::value)
			CreateSprites();
	}

	REFLECT(SpriteSheet)
	{
		{
			BEGIN_REFLECT(FSpriteSheetGrid) REFLECT_PROPERTY(Rows) REFLECT_PROPERTY(Columns) REFLECT_PROPERTY(CellSize);
		}
		{
			BEGIN_REFLECT(SpriteSheet)
			REFLECT_CONSTRUCTOR()
			REFLECT_PROPERTY("Source", GetSource, SetSource)
			REFLECT_PROPERTY("Grid", GetGrid, SetGrid) /* REFLECT_PROPERTY("Sprites", mSprites)*/;
		}

		rttr::type::register_wrapper_converter_for_base_classes<Ref<SpriteSheet>>();
	}

} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::SpriteSheet)