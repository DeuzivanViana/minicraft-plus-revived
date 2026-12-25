#include "minicraft/entity/furniture/Bed.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/util/MyUtils.h"

namespace minicraft {

HashMap<DyeItem::DyeColor*, SpriteLinker::LinkedSprite*>* Bed::sprites = nullptr;
HashMap<DyeItem::DyeColor*, SpriteLinker::LinkedSprite*>* Bed::itemSprites = nullptr;
HashMap<Player*, Bed*>* Bed::sleepingPlayers = nullptr;
HashMap<Player*, Level*>* Bed::sleepingLevels = nullptr;

void Bed::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	DyeItem::DyeColor::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprites = new HashMap<DyeItem::DyeColor*, SpriteLinker::LinkedSprite*>();
	itemSprites = new HashMap<DyeItem::DyeColor*, SpriteLinker::LinkedSprite*>();

	for (DyeItem::DyeColor* color : DyeItem::DyeColor::values()) {
		sprites->put(color, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, color->toString().toLowerCase() + u"_bed"_s));
		itemSprites->put(
			color, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, color->toString().toLowerCase() + u"_bed"_s));
	}
	sleepingPlayers = new HashMap<Player*, Bed*>();
	sleepingLevels = new HashMap<Player*, Level*>();
}

Furniture* Bed::copy() {
	return new Bed(color);
}

Bed::Bed() : Bed(DyeItem::DyeColor::RED) {}

Bed::Bed(DyeItem::DyeColor* color)
	: Furniture(
		  MyUtils::capitalizeFully(color->toString().replace(u'_', u' ')) + u" Bed"_s, sprites->get(color), itemSprites->get(color), 3, 2) {
	this->color = color;
}

bool Bed::use(Player* player) {
	if (checkCanSleep(player)) { // If it is late enough in the day to sleep...

		// Set the player spawn coord. to their current position, in tile coords (hence " >> 4")
		player->spawnx = player->x >> 4;
		player->spawny = player->y >> 4;

		sleepingPlayers->put(player, this);
		sleepingLevels->put(player, player->getLevel());
		player->remove();
	}

	return true;
}

bool Bed::checkCanSleep(Player* player) {
	if (inBed(player)) {
		return false;
	}

	if (!(Updater::tickCount >= Updater::sleepStartTime || (Updater::tickCount < Updater::sleepEndTime && Updater::pastDay1))) {
		// It is too early to sleep; display how much time is remaining.
		int sec = toInt(Math::ceil((Updater::sleepStartTime - Updater::tickCount) * 1.0
								   / Updater::normSpeed)); // gets the seconds until sleeping is allowed. // normSpeed is in tiks/sec.
		String note = Localization::getLocalized(u"minicraft.notification.cannot_sleep"_s, Array<Object*> {box(sec / 60), box(sec % 60)});
		Game::notifications->add(note); // Add the notification displaying the time remaining in minutes and seconds.

		return false;
	}

	return true;
}

bool Bed::sleeping() {
	return !sleepingPlayers->isEmpty() && sleepingPlayers->size() >= Host::getPlayerCount(); // The night only passes when nobody is awake.
}

bool Bed::inBed(Player* player) {
	return sleepingPlayers->containsKey(player);
}

Level* Bed::getBedLevel(Player* player) {
	Bed* bed = sleepingPlayers->get(player);
	if (bed == nullptr) {
		return nullptr;
	}
	return bed->getLevel();
}

void Bed::removePlayer(Player* player) {
	sleepingPlayers->remove(player);
	sleepingLevels->remove(player);
}

void Bed::removePlayers() {
	sleepingPlayers->clear();
	sleepingLevels->clear();
}

void Bed::restorePlayer(Player* player) {
	if (sleepingPlayers->remove(player) != nullptr) {
		sleepingLevels->remove(player)->add(player); // The bed itself could be gone.
	}
}

void Bed::restorePlayers() {
	for (Player* p : *sleepingPlayers->keySet()) {
		sleepingLevels->get(p)->add(p);
	}

	removePlayers();
}

} // namespace minicraft
