#include "minicraft/item/HeartItem.h"

#include "minicraft/core/Updater.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* HeartItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(new HeartItem(u"Obsidian Heart"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_heart"_s), 5));

	return items;
}

HeartItem::HeartItem(String name, SpriteLinker::LinkedSprite* sprite, int health) : HeartItem(name, sprite, 1, health) {}

HeartItem::HeartItem(String name, SpriteLinker::LinkedSprite* sprite, int count, int health) : StackableItem(name, sprite, count) {
	this->health = health;
	staminaCost = 7;
}

bool HeartItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	bool success = false;

	if ((Player::baseHealth + Player::extraHealth) < Player::maxHealth) {
		Player::extraHealth += health; // Permanent increase of health by health variable (Basically 5)
		player->health += health;      // Adds health to the player when used. (Almost like absorbing the item's power first time)
		success = true;
	} else {
		Updater::notifyAll(u"Health increase is at max!"_s); // When at max, health cannot be increased more and doesn't consume item
		return false;
	}

	return StackableItem::interactOn(success);
}

bool HeartItem::interactsWithWorld() {
	return false;
}

HeartItem* HeartItem::copy() {
	return new HeartItem(getName(), sprite, count, health);
}

} // namespace minicraft
