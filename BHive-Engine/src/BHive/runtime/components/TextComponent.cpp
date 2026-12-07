#include "TextComponent.h"
#include "runtime/GameObject.h"

namespace BHive
{
	template <typename A>
	void Serialize(A &ar, FTextStyle &style)
	{
		ar(MAKE_NVP("TextColor", style.TextColor), MAKE_NVP("Thickness", style.Thickness), MAKE_NVP("Smoothness", style.Smoothness), MAKE_NVP("OutlineColor", style.OutlineColor), MAKE_NVP("OutlineThickness", style.OutlineThickness), MAKE_NVP("OutlineSmoothness", style.OutlineSmoothness));
	}

	template <typename A>
	void Serialize(A &ar, FTextParams &params)
	{
		ar(MAKE_NVP("Kerning", params.Kerning), MAKE_NVP("LineSpacing", params.LineSpacing), MAKE_NVP("Style", params.Style));
	}

	template <typename Ar>
	void TextComponent::Serialize(Ar &ar)
	{
		ar(MAKE_NVP(Size), MAKE_NVP(Params), MAKE_NVP(Text));
	}

	REFLECT(TextComponent)
	{
		{
			BEGIN_REFLECT(FTextStyle)
			REFLECT_PROPERTY(TextColor)
			REFLECT_PROPERTY(Thickness)
			REFLECT_PROPERTY(Smoothness)
			REFLECT_PROPERTY(OutlineColor)
			REFLECT_PROPERTY(OutlineThickness)
			REFLECT_PROPERTY(OutlineSmoothness);
		}
		{
			BEGIN_REFLECT(FTextParams)
			REFLECT_PROPERTY(Kerning)
			REFLECT_PROPERTY(LineSpacing)
			REFLECT_PROPERTY(Style);
		}
		{
			BEGIN_REFLECT(TextComponent)
			(META_DATA(ClassMetaData_ComponentSpawnable, true)) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(Size) REFLECT_PROPERTY(Params) REFLECT_PROPERTY(Text) COMPONENT_IMPL();
		}
	}

} // namespace BHive

REGISTER_COMPONENT_SERIALIZER(BHive::TextComponent)