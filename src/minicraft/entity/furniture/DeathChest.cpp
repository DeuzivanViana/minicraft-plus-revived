#include "minicraft/entity/furniture/DeathChest.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/multiplayer/Host.h"

namespace minicraft {

SpriteLinker::LinkedSprite* DeathChest::normalSprite = nullptr;
SpriteLinker::LinkedSprite* DeathChest::redSprite = nullptr;

void DeathChest::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	normalSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"chest"_s);
	redSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"red_chest"_s);
}

DeathChest::DeathChest() : Chest(u"Death Chest"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"dungeon_chest"_s)) {
	inventory = new CustomInventory(this);
	this->sprite = normalSprite;

	/// Set the expiration time based on the world difficulty.
	if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.easy"_s))) {
		time = 450 * Updater::normSpeed;
	} else if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.normal"_s))) {
		time = 300 * Updater::normSpeed;
	} else if (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s))) {
		time = 150 * Updater::normSpeed;
	}
}

DeathChest::DeathChest(Player* player) : DeathChest() {
	this->x = player->x;
	this->y = player->y;
	for (Item* i : *player->getInventory()->getItems()) {
		inventory->add(i->copy());
	}
}

void DeathChest::tick() {
	Chest::tick();
	//name = "Death Chest:"; // add the current

	if (inventory->invSize() == 0) {
		remove();
	}

	if (time < 30 * Updater::normSpeed) { // If there is less than 30 seconds left...
		redtick += reverse ? -1 : 1;      // inc/dec-rement redtick, changing the red shading.

		/// These two statements keep the red color oscillating.
		if (redtick > 13) {
			reverse = true;
			this->sprite = normalSprite;
		}
		if (redtick < 0) {
			reverse = false;
			this->sprite = redSprite;
		}
	}

	if (time > 0) {
		time--; // Decrement the time if it is not already zero.
	}

	if (time == 0) {
		die(); // Remove the death chest when the time expires, spilling all the contents.
	}
}

void DeathChest::render(Screen* screen) {
	Chest::render(screen);
	String timeString = (time / Updater::normSpeed) + u"S"_s;
	Font::draw(
		timeString, screen, x - Font::textWidth(timeString) / 2, y - Font::textHeight() - getBounds()->getHeight() / 2, Color::WHITE);
}

bool DeathChest::use(Player* player) {
	return false;
}

void DeathChest::take(Player* player) {}

void DeathChest::touchedBy(Entity* other) {
	if (instanceOf<Player>(other) && !Host::isInMenu(cast<Player>(other))) {
		Inventory* playerInv = cast<Player>(other)->getInventory();
		for (Item* i : *inventory->getItems()) {
			if (playerInv->add(i) != nullptr) {
				Game::notifications->add(u"Your inventory is full!"_s);
				return;
			}

			inventory->removeItem(i);
		}

		remove();
		Game::notifications->add(Localization::getLocalized(u"minicraft.notification.death_chest_retrieved"_s, Array<Object*>()));
	}
}

Inventory* DeathChest::getInventory() {
	return inventory;
}

DeathChest::CustomInventory::CustomInventory(DeathChest* outer) : outer(outer) {
	unlimited = true;
}

} // namespace minicraft
