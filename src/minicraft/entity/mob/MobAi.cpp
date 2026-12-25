#include "minicraft/entity/mob/MobAi.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/mod/script/ModScripts.h"

namespace minicraft {

MobAi::MobAi(Array<Array<SpriteLinker::LinkedSprite*>> sprites, int maxHealth, int lifetime, int rwTime, int rwChance)
	: Mob(sprites, maxHealth) {
	this->lifetime = lifetime;
	randomWalkTime = 0;
	randomWalkDuration = rwTime;
	randomWalkChance = rwChance;
	xmov = 0;
	ymov = 0;
	walkTime = 2;
}

void MobAi::handleDespawn() {
	double player = level->distanceOfClosestPlayer(this);
	if (player > getDespawnDistance() && removeWhenFarAway(player)) {
		remove();
		return;
	}

	int noDespawnDistance = getNoDespawnDistance();
	// Randomly despawns if the time elapsed longer than 30 seconds farer than noDespawnDistance.
	if (noActionTime > 1800 && this->random->nextInt(800) == 0 && player > noDespawnDistance && removeWhenFarAway(player)) {
		remove();
	} else if (player < noDespawnDistance) {
		noActionTime = 0;
	}
}

bool MobAi::isWithinLight() {
	for (Entity* e : *level->getEntitiesInRect(lambda<Predicate<Entity*>>([=, this](Entity* e) -> bool { return instanceOf<Lantern>(e); }),
			 new Rectangle(x, y, 8, 8, Rectangle::CENTER_DIMS))) {
		if (instanceOf<Lantern>(e) && isWithin(e->getLightRadius(), e)) {
			return true;
		}
	}
	for (Point* p : level->getAreaTilePositions(x, y, 5)) {
		Tile* t = level->getTile(p->x, p->y);
		int xx = Math::abs(x - p->x);
		int yy = Math::abs(y - p->y);
		int l = t->getLightRadius(level, p->x, p->y);
		if (xx * xx + yy * yy <= l * l) {
			return true;
		}
	}

	return false;
}

bool MobAi::skipTick() {
	return slowtick && (tickTime + 1) % 4 == 0;
}

void MobAi::tick() {
	Mob::tick();

	if (lifetime > 0) {
		age++;
		if (age > lifetime) {
			bool playerClose = getLevel()->entityNearPlayer(this);

			if (!playerClose) {
				remove();
				return;
			}
		}
	}

	if (getLevel() != nullptr) {
		bool foundPlayer = false;
		for (Player* p : level->getPlayers()) {
			if (p->isWithin(8, this) && p->potioneffects->containsKey(PotionType::Time)) {
				foundPlayer = true;
				break;
			}
		}

		slowtick = foundPlayer;
	}

	if (skipTick()) {
		return;
	}

	if (!move(xmov * speed, ymov * speed)) {
		xmov = 0;
		ymov = 0;
	}

	if (random->nextInt(randomWalkChance) == 0) { // If the mob could not or did not move, or a random small chance occurred...
		randomizeWalkDir(true);                   // Set random walk direction.
	}

	if (randomWalkTime > 0) {
		randomWalkTime--;
	}
}

void MobAi::render(Screen* screen) {
	int xo = x - 8;
	int yo = y - 11;

	SpriteLinker::LinkedSprite* curSprite = sprites[dir->getDir()][modulo(walkDist >> 3, sprites[dir->getDir()].length)];
	if (hurtTime > 0) {
		screen->render(xo, yo, curSprite->getSprite(), true);
	} else {
		screen->render(xo, yo, curSprite->getSprite());
	}
}

bool MobAi::move(int xd, int yd) {
	return Mob::move(xd, yd);
}

void MobAi::doHurt(int damage, Direction* attackDir) {
	if (isRemoved() || hurtTime > 0) {
		return;
	} // If the mob has been hurt recently and hasn't cooled down, don't continue

	Player* player = getClosestPlayer();
	if (player != nullptr) { // If there is a player in the level

		/// Play the hurt sound only if the player is less than 80 entity coordinates away; or 5 tiles away.
		int xd = player->x - x;
		int yd = player->y - y;
		if (xd * xd + yd * yd < 80 * 80) {
			Sound::play(u"monsterhurt"_s);
		}
	}
	level->add(new TextParticle(u""_s + damage, x, y,
		Color::RED)); // Make a text particle at this position in this level, bright red and displaying the damage inflicted

	Mob::doHurt(damage, attackDir);
}

bool MobAi::canWool() {
	return true;
}

void MobAi::randomizeWalkDir(bool byChance) {
	// Boolean specifies if this method, from where it's called, is called every tick, or after a random chance.
	if (!byChance && random->nextInt(randomWalkChance) != 0) {
		return;
	}

	randomWalkTime = randomWalkDuration; // Set the mob to walk about in a random direction for a time

	// Set the random direction; randir is from -1 to 1.
	xmov = (random->nextInt(3) - 1);
	ymov = (random->nextInt(3) - 1);
}

void MobAi::dropItem(int mincount, int maxcount, Array<Item*> items) {
	int count = random->nextInt(maxcount - mincount + 1) + mincount;
	for (int i = 0; i < count; i++) {
		level->dropItem(x, y, items);
	}
}

bool MobAi::checkStartPos(Level* level, int x, int y, int playerDist, int soloRadius) {
	Player* player = level->getClosestPlayer(x, y);
	if (player != nullptr) {
		int xd = player->x - x;
		int yd = player->y - y;

		if (xd * xd + yd * yd < playerDist * playerDist) {
			return false;
		}
	}

	int r = level->monsterDensity * soloRadius; // Get no-mob radius

	if (level->getEntitiesInRect(new Rectangle(x, y, r * 2, r * 2, Rectangle::CENTER_DIMS))->size() > 0) {
		return false;
	}

	return level->getTile(x >> 4, y >> 4)->maySpawn(); // The last check.
}

void MobAi::die(int points) {
	die(points, 0);
}

void MobAi::die(int points, int multAdd) {
	ModScripts::callWorlds("creatureDied", {ModScripts::toValue(this)});
	for (Player* p : level->getPlayers()) {
		p->addScore(points); // Add score for mob death
		if (multAdd != 0) {
			p->addMultiplier(multAdd);
		}
	}

	Mob::die();
}

} // namespace minicraft
