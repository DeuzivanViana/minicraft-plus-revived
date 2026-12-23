#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/TileItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Item;

class WoolItem : public TileItem {
public:
	static ArrayList<Item*>* getAllInstances();
	DyeItem::DyeColor* color = nullptr;
	WoolItem(String name, SpriteLinker::LinkedSprite* sprite, DyeItem::DyeColor* color);
	TileItem* copy() override;
};

} // namespace minicraft
