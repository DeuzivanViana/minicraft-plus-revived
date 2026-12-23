#include "minicraft/item/DyeItem.h"

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/util/MyUtils.h"

namespace minicraft {

ArrayList<Item*>* DyeItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	for (DyeItem::DyeColor* color : DyeItem::DyeColor::values()) {
		items->add(new DyeItem(MyUtils::capitalizeFully(color->toString().replace(u'_', u' ')) + u" Dye"_s,
			new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, color->toString().toLowerCase() + u"_dye"_s), color));
	}

	return items;
}

DyeItem::DyeItem(String name, SpriteLinker::LinkedSprite* sprite, DyeItem::DyeColor* color) : StackableItem(name, sprite) {
	this->color = color;
}

DyeItem* DyeItem::copy() {
	return new DyeItem(getName(), sprite, color);
}

DyeItem::DyeColor* DyeItem::DyeColor::BLACK = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::RED = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::GREEN = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::BROWN = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::BLUE = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::PURPLE = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::CYAN = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::LIGHT_GRAY = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::GRAY = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::PINK = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::LIME = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::YELLOW = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::LIGHT_BLUE = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::MAGENTA = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::ORANGE = nullptr;
DyeItem::DyeColor* DyeItem::DyeColor::WHITE = nullptr;

Array<DyeItem::DyeColor*> DyeItem::DyeColor::values() {
	return {BLACK, RED, GREEN, BROWN, BLUE, PURPLE, CYAN, LIGHT_GRAY, GRAY, PINK, LIME, YELLOW, LIGHT_BLUE, MAGENTA, ORANGE, WHITE};
}

DyeItem::DyeColor* DyeItem::DyeColor::valueOf(String name) {
	return enumValueOf(values(), name);
}

void DyeItem::DyeColor::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	BLACK = new DyeItem::DyeColor(u"BLACK"_s, 0, 0x1'1D1D21);
	RED = new DyeItem::DyeColor(u"RED"_s, 1, 0x1'B02E26);
	GREEN = new DyeItem::DyeColor(u"GREEN"_s, 2, 0x1'5E7C16);
	BROWN = new DyeItem::DyeColor(u"BROWN"_s, 3, 0x1'835432);
	BLUE = new DyeItem::DyeColor(u"BLUE"_s, 4, 0x1'3C44AA);
	PURPLE = new DyeItem::DyeColor(u"PURPLE"_s, 5, 0x1'8932B8);
	CYAN = new DyeItem::DyeColor(u"CYAN"_s, 6, 0x1'169C9C);
	LIGHT_GRAY = new DyeItem::DyeColor(u"LIGHT_GRAY"_s, 7, 0x1'9D9D97);
	GRAY = new DyeItem::DyeColor(u"GRAY"_s, 8, 0x1'474F52);
	PINK = new DyeItem::DyeColor(u"PINK"_s, 9, 0x1'F38BAA);
	LIME = new DyeItem::DyeColor(u"LIME"_s, 10, 0x1'80C71F);
	YELLOW = new DyeItem::DyeColor(u"YELLOW"_s, 11, 0x1'FED83D);
	LIGHT_BLUE = new DyeItem::DyeColor(u"LIGHT_BLUE"_s, 12, 0x1'3AB3DA);
	MAGENTA = new DyeItem::DyeColor(u"MAGENTA"_s, 13, 0x1'C74EBD);
	ORANGE = new DyeItem::DyeColor(u"ORANGE"_s, 14, 0x1'F9801D);
	WHITE = new DyeItem::DyeColor(u"WHITE"_s, 15, 0x1'F9FFFE);
}

DyeItem::DyeColor::DyeColor(String enumName, int enumOrdinal, int color) : Enum(enumName, enumOrdinal) {
	this->color = color;
}

} // namespace minicraft
