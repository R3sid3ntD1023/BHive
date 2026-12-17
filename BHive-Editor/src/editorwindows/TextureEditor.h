#pragma once

#include "TAssetEditor.h"
#include "gfx/Texture.h"

namespace BHive
{
	class TextureEditor : public TAssetEditor<Texture2D>
	{
	protected:
		virtual void OnUpdateContent() override;

		void OnSetContext(Ref<Texture2D> asset) override;

	private:
		FSubTexture mSubTexture;
	};

} // namespace BHive