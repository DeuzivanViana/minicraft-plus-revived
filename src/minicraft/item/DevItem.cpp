#include "minicraft/item/DevItem.h"

#include "minicraft/core/Updater.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

ArrayList<Item*>* DevItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	items->add(
		new DevItem(u"Speed Trinket"_s, (new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"potion"_s))->setColor(217)));
	items->add(new DevItem(u"Heart of the Creator"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_heart"_s)));

	return items;
}

DevItem::DevItem(String name, SpriteLinker::LinkedSprite* sprite) : DevItem(name, sprite, 1) {}

DevItem::DevItem(String name, SpriteLinker::LinkedSprite* sprite, int count) : StackableItem(name, sprite, count) {
	staminaCost = 20;
	this->name = name;
}

bool DevItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	bool success = false;

	switch (indexOfString(name, {u"Speed Trinket"_s, u"Heart of the Creator"_s})) {
		case 0: // "Speed Trinket"
			PotionItem::applyPotion(player, PotionType::Speed, 128000);
			return true;
		case 1: // "Heart of the Creator"
			if ((Player::baseHealth + Player::extraHealth) < Player::maxHealth) {
				Player::extraHealth += 20; // Permanent increase of health by health variable (Basically 5)
				player->health += 20;      // Adds health to the player when used. (Almost like absorbing the item's power first time)
				success = true;
			} else {
				Updater::notifyAll(
					u"Health increase is at max!"_s); // When at max, health cannot be increased more and doesn't consume item
				return false;
			}
	}

	return StackableItem::interactOn(success);
}

bool DevItem::interactsWithWorld() {
	return false;
}

DevItem* DevItem::copy() {
	return new DevItem(getName(), sprite, count);
}

} // namespace minicraft
