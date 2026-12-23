#include "minicraft/entity/mob/EnemyMob.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"

namespace minicraft {

void EnemyMob::handleDespawn() {
	if (level->depth == 0 && Updater::tickCount >= Updater::dayLength / 4 && Updater::tickCount <= Updater::dayLength / 2) {
		if (isWithinLight()) {
			// If it is now morning and on the surface, the mob despawns when it is within light.
			MobAi::handleDespawn();
		} else if (!isWithinLight()) {
			// Otherwise, it despawns when it is not within light.
			MobAi::handleDespawn();
		}
	}
}

EnemyMob::EnemyMob(int lvl, Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites, int health, bool isFactor, int detectDist,
	int lifetime, int rwTime, int rwChance)
	: MobAi(lvlSprites[0],
		  isFactor ? (lvl == 0 ? 1 : lvl * lvl) * health * Double(Math::pow(2, Settings::getIdx(u"diff"_s))).intValue() : health, lifetime,
		  rwTime, rwChance) {
	this->lvl = lvl == 0 ? 1 : lvl;
	this->lvlSprites = Arrays::copyOf(lvlSprites, lvlSprites.length);
	this->detectDist = detectDist;
}

EnemyMob::EnemyMob(int lvl, Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites, int health, bool isFactor, int detectDist,
	int rwTime, int rwChance)
	: EnemyMob(lvl, lvlSprites, health, isFactor, detectDist, 60 * Updater::normSpeed, rwTime, rwChance) {}

EnemyMob::EnemyMob(int lvl, Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites, int health, int detectDist)
	: EnemyMob(lvl, lvlSprites, health, true, detectDist, 60, 200) {}

void EnemyMob::tick() {
	MobAi::tick();

	Player* player = getClosestPlayer();
	if (player != nullptr && !Bed::sleeping() && randomWalkTime <= 0
		&& !Game::isMode(
			u"minicraft.settings.mode.creative"_s)) { // Checks if player is on zombie's level, if there is no time left on randonimity timer, and if the player is not in creative.
		int xd = player->x - x;
		int yd = player->y - y;
		if (xd * xd + yd * yd < detectDist * detectDist) {
			/// If player is less than 6.25 tiles away, then set move dir towards player
			int sig0 = 1; // This prevents too precise estimates, preventing mobs from bobbing up and down.
			this->xmov = this->ymov = 0;
			if (xd < sig0) {
				this->xmov = -1;
			}
			if (xd > sig0) {
				this->xmov = +1;
			}
			if (yd < sig0) {
				this->ymov = -1;
			}
			if (yd > sig0) {
				this->ymov = +1;
			}
		} else {
			// If the enemy was following the player, but has now lost it, it stops moving.
			// *That would be nice, but I'll just make it move randomly instead.
			randomizeWalkDir(false);
		}
	}
}

void EnemyMob::render(Screen* screen) {
	sprites = lvlSprites[lvl - 1];
	MobAi::render(screen);
}

void EnemyMob::touchedBy(Entity* entity) {
	// If an entity (like the player) touches the enemy mob
	MobAi::touchedBy(entity);
	// Hurts the player, damage is based on lvl.
	if (instanceOf<Player>(entity)) {
		cast<Player>(entity)->hurt(this, lvl * (Settings::get(u"diff"_s)->equals(box(u"minicraft.settings.difficulty.hard"_s)) ? 2 : 1));
	}
}

void EnemyMob::die() {
	MobAi::die(50 * lvl, 1);
}

bool EnemyMob::checkStartPos(Level* level, int x, int y) {
	// Find a place to spawn the mob
	int r = (level->depth == -4 ? (Game::isMode(u"minicraft.settings.mode.score"_s) ? 22 : 15) : 13);

	if (!MobAi::checkStartPos(level, x, y, 60, r)) {
		return false;
	}

	x = x >> 4;
	y = y >> 4;

	Tile* t = level->getTile(x, y);

	if (level->depth == -4) {
		if (t != Tiles::get(u"Obsidian"_s)) {
			return false;
		}
	} else if (t != Tiles::get(u"Stone Door"_s) && t != Tiles::get(u"Wood Door"_s) && t != Tiles::get(u"Obsidian Door"_s)
			   && t != Tiles::get(u"wheat"_s) && t != Tiles::get(u"farmland"_s)) {
		// Prevents mobs from spawning on lit tiles, farms, or doors (unless in the dungeons)
		return !level->isLight(x, y);
	} else {
		return false;
	}

	return true;
}

int EnemyMob::getMaxLevel() {
	return lvlSprites.length;
}

} // namespace minicraft
