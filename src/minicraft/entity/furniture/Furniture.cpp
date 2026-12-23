#include "minicraft/entity/furniture/Furniture.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/FurnitureItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/level/Level.h"
#include "platform/Platform.h"

namespace minicraft {

Furniture::Furniture(String name, SpriteLinker::LinkedSprite* sprite, SpriteLinker::LinkedSprite* itemSprite)
	: Furniture(name, sprite, itemSprite, 3, 3) {}

Furniture::Furniture(String name, SpriteLinker::LinkedSprite* sprite, SpriteLinker::LinkedSprite* itemSprite, int xr, int yr)
	: Entity(xr, yr) {
	// All of these are 2x2 on the spritesheet; radius is for collisions only.

	this->name = name;
	this->sprite = sprite;
	this->itemSprite = itemSprite;
}

Furniture* Furniture::copy() {
	try {
		return cast<Furniture>(Class::of(this)->newInstance());
	} catch (Exception* ex) {
		(void)ex;
		ex->printStackTrace();
	}
	return new Furniture(name, sprite, itemSprite);
}

void Furniture::tick() {
	// Moves the furniture in the correct direction.
	move(pushDir->getX(), pushDir->getY());
	pushDir = Direction::NONE;

	if (pushTime > 0) {
		pushTime--;
	} else {
		// Update pushTime by subtracting 1.
		multiPushTime = 0;
	}
}

void Furniture::render(Screen* screen) {
	screen->render(x - 8, y - 8, sprite);
}

bool Furniture::use(Player* player) {
	return false;
}

bool Furniture::blocks(Entity* e) {
	return true; // Furniture blocks all entities, even non-solid ones like arrows.
}

void Furniture::touchedBy(Entity* entity) {
	if (instanceOf<Player>(entity)) {
		tryPush(cast<Player>(entity));
	}
}

bool Furniture::interact(Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<PowerGloveItem>(item)) {
		Sound::play(u"monsterhurt"_s);
		remove();
		if (player->activeItem != nullptr && !(instanceOf<PowerGloveItem>(player->activeItem))) {
			player->getLevel()->dropItem(player->x, player->y, player->activeItem);
		} // Put whatever item the player is holding into their inventory
		player->activeItem = new FurnitureItem(this); // Make this the player's current item.
		return true;
	}
	return false;
}

bool Furniture::canWool() {
	return true;
}

} // namespace minicraft
