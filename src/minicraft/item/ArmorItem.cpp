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
	return StackableItem::interactOn(putOn(player));
}

bool ArmorItem::putOn(Player* player, bool isFree) {
	if (player->curArmor != nullptr || !(isFree || player->payStamina(staminaCost))) {
		return false;
	}
	player->curArmor = this; // Set the current armor being worn to this.
	player->armor = isWorn() ? left : toInt(armor * Player::maxArmor); // Armor is how many hits are left
	return true;
}

ArmorItem* ArmorItem::takeOff(Player* player) {
	if (player->curArmor == nullptr) {
		return nullptr;
	}
	ArmorItem* item = player->curArmor->copy();
	item->count = 1;
	item->left = player->armor < toInt(item->armor * Player::maxArmor) ? Math::max(player->armor, 1) : -1;
	player->curArmor = nullptr;
	player->armor = 0;
	return item;
}

double ArmorItem::getLeft() {
	return isWorn() ? Math::min(1.0, left / Math::max(1.0, static_cast<double>(armor * Player::maxArmor))) : 1;
}

bool ArmorItem::stacksWith(Item* other) {
	return !isWorn() && StackableItem::stacksWith(other) && !cast<ArmorItem>(other)->isWorn();
}

String ArmorItem::getData() {
	return isWorn() ? StackableItem::getData() + u"~"_s + left : StackableItem::getData();
}

void ArmorItem::readWear(String text) {
	try {
		left = Math::max(1, Math::min(Integer::parseInt(text), toInt(armor * Player::maxArmor)));
		count = 1;
	} catch (NumberFormatException*) { // A damaged save has a new one.
	}
}

bool ArmorItem::interactsWithWorld() {
	return false;
}

ArmorItem* ArmorItem::copy() {
	auto* copy = new ArmorItem(getName(), sprite, count, armor, level);
	copy->left = left;
	return copy;
}

} // namespace minicraft
