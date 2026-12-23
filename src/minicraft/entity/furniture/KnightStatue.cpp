#include "minicraft/entity/furniture/KnightStatue.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"

namespace minicraft {

KnightStatue::KnightStatue(int health)
	: Furniture(u"KnightStatue"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"knight_statue"_s),
		  new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"knight_statue"_s), 3, 2) {
	bossHealth = health;
}

bool KnightStatue::interact(Player* player, Item* heldItem, Direction* attackDir) {
	if (!ObsidianKnight::active) {
		if (touches == 0) { // Touched the first time.
			Game::notifications->add(Localization::getLocalized(u"minicraft.notifications.statue_tapped"_s, Array<Object*>()));
			touches++;
		} else if (touches == 1) { // Touched the second time.
			Game::notifications->add(Localization::getLocalized(u"minicraft.notifications.statue_touched"_s, Array<Object*>()));
			touches++;
		} else { // Touched the third time.
			// Awoken notifications is in Boss class
			// Summon the Obsidian Knight boss
			ObsidianKnight* obk = new ObsidianKnight(bossHealth);
			level->add(obk, x, y, false);
			Furniture::remove(); // Removing this statue.
		}

		return true;
	} else { // The boss is active.
		Game::notifications->add(Localization::getLocalized(u"minicraft.notification.boss_limit"_s, Array<Object*>()));
		return false;
	}
}

void KnightStatue::tryPush(Player* player) {}

Furniture* KnightStatue::copy() {
	return new KnightStatue(bossHealth);
}

int KnightStatue::getBossHealth() {
	return bossHealth;
}

} // namespace minicraft
