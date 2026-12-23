#include "minicraft/item/WoolItem.h"

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/util/MyUtils.h"

namespace minicraft {

ArrayList<Item*>* WoolItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	for (DyeItem::DyeColor* color : DyeItem::DyeColor::values()) {
		items->add(new WoolItem(MyUtils::capitalizeFully(color->toString().replace(u'_', u' ')) + u" Wool"_s,
			new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, color->toString().toLowerCase() + u"_wool"_s), color));
	}

	return items;
}

WoolItem::WoolItem(String name, SpriteLinker::LinkedSprite* sprite, DyeItem::DyeColor* color)
	: TileItem(name, sprite, new TileItem::TileModel(name), Array<String> {u"hole"_s, u"water"_s}) {
	this->color = color;
}

TileItem* WoolItem::copy() {
	return new WoolItem(getName(), sprite, color);
}

} // namespace minicraft
