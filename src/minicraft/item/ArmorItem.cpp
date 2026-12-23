#include "minicraft/item/ArmorItem.h"

#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* ArmorItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(
		new ArmorItem(u"Leather Armor"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"leather_armor"_s), 0.3f, 1));
	items->add(new ArmorItem(u"Snake Armor"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"snake_armor"_s), 0.4f, 2));
	items->add(new ArmorItem(u"Iron Armor"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"iron_armor"_s), 0.5f, 3));
	items->add(new ArmorItem(u"Gold Armor"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"gold_armor"_s), 0.7f, 4));
	items->add(new ArmorItem(u"Gem Armor"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"gem_armor"_s), 1.0f, 5));

	return items;
}

ArmorItem::ArmorItem(String name, SpriteLinker::LinkedSprite* sprite, float health, int level)
	: ArmorItem(name, sprite, 1, health, level) {}

ArmorItem::ArmorItem(String name, SpriteLinker::LinkedSprite* sprite, int count, float health, int level)
	: StackableItem(name, sprite, count) {
	this->armor = health;
	this->level = level;
	staminaCost = 9;
}

bool ArmorItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	bool success = false;
	if (player->curArmor == nullptr && player->payStamina(staminaCost)) {
		player->curArmor = this;                         // Set the current armor being worn to this.
		player->armor = toInt(armor * Player::maxArmor); // Armor is how many hits are left
		success = true;
	}

	return StackableItem::interactOn(success);
}

bool ArmorItem::interactsWithWorld() {
	return false;
}

ArmorItem* ArmorItem::copy() {
	return new ArmorItem(getName(), sprite, count, armor, level);
}

} // namespace minicraft
