#include "minicraft/item/StackableItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"

namespace minicraft {

ArrayList<Item*>* StackableItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(new StackableItem(u"Wood"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"wood"_s)));
	items->add(new StackableItem(u"Leather"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"leather"_s)));
	items->add(new StackableItem(u"Wheat"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"wheat"_s)));
	items->add(new StackableItem(u"Key"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"key"_s)));
	items->add(new StackableItem(u"Arrow"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"arrow"_s)));
	items->add(new StackableItem(u"String"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"string"_s)));
	items->add(new StackableItem(u"Coal"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"coal"_s)));
	items->add(new StackableItem(u"Iron Ore"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"iron_ore"_s)));
	items->add(new StackableItem(u"Lapis"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"lapis"_s)));
	items->add(new StackableItem(u"Gold Ore"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"gold_ore"_s)));
	items->add(new StackableItem(u"Iron"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"iron_ingot"_s)));
	items->add(new StackableItem(u"Gold"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"gold_ingot"_s)));
	items->add(new StackableItem(u"Gunpowder"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"gunpowder"_s)));
	items->add(new StackableItem(u"Slime"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"slime"_s)));
	items->add(new StackableItem(u"Glass"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"glass"_s)));
	items->add(new StackableItem(u"Cloth"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cloth"_s)));
	items->add(new StackableItem(u"Gem"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"gem"_s)));
	items->add(new StackableItem(u"Scale"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"scale"_s)));
	items->add(new StackableItem(u"Shard"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"shard"_s)));
	items->add(new StackableItem(u"Cloud Ore"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cloud_ore"_s)));
	items->add(new StackableItem(u"Glass Bottle"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"glass_bottle"_s)));
	items->add(new StackableItem(u"Tomato"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"tomato"_s)));
	items->add(new StackableItem(u"Bone"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"bone"_s)));
	items->add(new StackableItem(u"Fertilizer"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"fertilizer"_s)));

	return items;
}

StackableItem::StackableItem(String name, SpriteLinker::LinkedSprite* sprite) : Item(name, sprite) {
	count = 1;
}

StackableItem::StackableItem(String name, SpriteLinker::LinkedSprite* sprite, int count) : StackableItem(name, sprite) {
	this->count = count;
}

bool StackableItem::stacksWith(Item* other) {
	return instanceOf<StackableItem>(other) && other->getName().equals(getName());
}

bool StackableItem::interactOn(bool subClassSuccess) {
	if (subClassSuccess && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		count--;
	}
	return subClassSuccess;
}

bool StackableItem::isDepleted() {
	return count <= 0;
}

StackableItem* StackableItem::copy() {
	return new StackableItem(getName(), sprite, count);
}

String StackableItem::toString() {
	return Item::toString() + u"-Stack_Size:"_s + count;
}

String StackableItem::getData() {
	return getName() + u"_"_s + count;
}

String StackableItem::getDisplayName() {
	String amt = (Math::min(count, 999)) + u" "_s;
	return u" "_s + amt + Localization::getLocalized(getName(), Array<Object*>());
}

} // namespace minicraft
