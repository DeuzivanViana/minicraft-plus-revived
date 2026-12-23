#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Item;

class DyeItem : public StackableItem {
public:
	class DyeColor;

	static ArrayList<Item*>* getAllInstances();
	DyeItem::DyeColor* color = nullptr;
	DyeItem(String name, SpriteLinker::LinkedSprite* sprite, DyeItem::DyeColor* color);
	class DyeColor : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_BLACK,
			ORD_RED,
			ORD_GREEN,
			ORD_BROWN,
			ORD_BLUE,
			ORD_PURPLE,
			ORD_CYAN,
			ORD_LIGHT_GRAY,
			ORD_GRAY,
			ORD_PINK,
			ORD_LIME,
			ORD_YELLOW,
			ORD_LIGHT_BLUE,
			ORD_MAGENTA,
			ORD_ORANGE,
			ORD_WHITE,
		};

		static DyeColor* BLACK;
		static DyeColor* RED;
		static DyeColor* GREEN;
		static DyeColor* BROWN;
		static DyeColor* BLUE;
		static DyeColor* PURPLE;
		static DyeColor* CYAN;
		static DyeColor* LIGHT_GRAY;
		static DyeColor* GRAY;
		static DyeColor* PINK;
		static DyeColor* LIME;
		static DyeColor* YELLOW;
		static DyeColor* LIGHT_BLUE;
		static DyeColor* MAGENTA;
		static DyeColor* ORANGE;
		static DyeColor* WHITE;

		static Array<DyeColor*> values();
		static DyeColor* valueOf(String name);

		int color = 0;
		DyeColor(String enumName, int enumOrdinal, int color);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	DyeItem* copy() override;
};

} // namespace minicraft
