#include "minicraft/entity/furniture/Spawner.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/entity/particle/FireParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/FurnitureItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "platform/Platform.h"

namespace minicraft {

void Spawner::initMob(MobAi* m) {
	mob = m;
	sprite->setColor(col = mob->col);

	if (instanceOf<EnemyMob>(m)) {
		lvl = cast<EnemyMob>(mob)->lvl;
		maxMobLevel = mob->getMaxLevel();
	} else {
		lvl = 1;
		maxMobLevel = 1;
	}

	if (lvl > maxMobLevel) {
		lvl = maxMobLevel;
	}
}

Spawner::Spawner(MobAi* m)
	: Furniture(getClassName(Class::of(m)) + u" Spawner"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"spawner"_s),
		  instanceOf<Cow>(m)        ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cow_spawner"_s)
		  : instanceOf<Pig>(m)      ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"pig_spawner"_s)
		  : instanceOf<Sheep>(m)    ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"sheep_spawner"_s)
		  : instanceOf<Slime>(m)    ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"slime_spawner"_s)
		  : instanceOf<Zombie>(m)   ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"zombie_spawner"_s)
		  : instanceOf<Creeper>(m)  ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"creeper_spawner"_s)
		  : instanceOf<Skeleton>(m) ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"skeleton_spawner"_s)
		  : instanceOf<Snake>(m)    ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"snake_spawner"_s)
		  : instanceOf<Knight>(m)   ? new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"knight_spawner"_s)
									: new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"air_wizard_spawner"_s),
		  7, 2) {
	rnd = new Random();
	health = 100;
	initMob(m);
	resetSpawnInterval();
}

String Spawner::getClassName(Class* c) {
	String fullName = c->getCanonicalName();
	return fullName.substring(fullName.lastIndexOf(u"."_s) + 1);
}

void Spawner::tick() {
	Furniture::tick();

	spawnTick--;
	if (spawnTick <= 0) {
		int chance = toInt(minMobSpawnChance * Math::pow(level->mobCount, 2)
						   / Math::pow(level->maxMobCount, 2)); // This forms a quadratic function that determines the mob spawn chance.
		if (chance <= 0 || random->nextInt(chance) == 0) {
			trySpawn();
		}
		resetSpawnInterval();
	}
}

void Spawner::resetSpawnInterval() {
	spawnTick = rnd->nextInt(maxSpawnInterval - minSpawnInterval + 1) + minSpawnInterval;
}

void Spawner::trySpawn() {
	if (level == nullptr) {
		return;
	}
	if (level->mobCount >= level->maxMobCount) {
		return;
	} // Can't spawn more entities
	if (instanceOf<EnemyMob>(mob)) {
		if (level->depth >= 0 && Updater::tickCount > Updater::sleepEndTime && Updater::tickCount < Updater::sleepStartTime) {
			return;
		} // Do not spawn if it is on the surface or above and it is under daylight.
		if (level->isLight(x >> 4, y >> 4)) {
			return;
		}
	}

	Player* player = getClosestPlayer();
	if (player == nullptr) {
		return;
	}
	int xd = player->x - x;
	int yd = player->y - y;

	if (xd * xd + yd * yd > ACTIVE_RADIUS * ACTIVE_RADIUS) {
		return;
	}

	MobAi* newmob = nullptr;
	try {
		if (instanceOf<EnemyMob>(mob)) {
			newmob = cast<MobAi>(Class::of(mob)->newInstance(lvl));
		} else {
			newmob = cast<MobAi>(Class::of(mob)->newInstance());
		}
	} catch (Exception* ex) {
		(void)ex;
		Logger::tag(u"Spawner"_s)->error(box(u"Spawner ERROR: could not spawn mob; error initializing mob instance:"_s));
		ex->printStackTrace();
		return;
	}

	Point* pos = new Point(x >> 4, y >> 4);
	Array<Point*> areaPositions = level->getAreaTilePositions(pos->x, pos->y, 1);
	ArrayList<Point*>* validPositions = new ArrayList<Point*>();
	for (Point* p : areaPositions) {
		if (!(!level->getTile(p->x, p->y)->mayPass(level, p->x, p->y, newmob)
				|| (instanceOf<EnemyMob>(mob) && level->getTile(p->x, p->y)->getLightRadius(level, p->x, p->y) > 0))) {
			validPositions->add(p);
		}
	}

	if (validPositions->size() == 0) {
		return;
	} // Cannot spawn mob.

	Point* spawnPos = validPositions->get(random->nextInt(validPositions->size()));

	newmob->x = spawnPos->x << 4;
	newmob->y = spawnPos->y << 4;

	level->add(newmob);
	Sound::play(u"monsterhurt"_s);
	for (int i = 0; i < 6; i++) {
		int randX = rnd->nextInt(16);
		int randY = rnd->nextInt(12);
		level->add(new FireParticle(x - 8 + randX, y - 6 + randY));
	}
}

bool Spawner::interact(Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);

		Sound::play(u"monsterhurt"_s);

		int dmg = 0;
		if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
			dmg = health;
		} else {
			dmg = tool->level + random->nextInt(2);

			if (tool->type == ToolType::Pickaxe) {
				dmg += random->nextInt(5) + 2;
			}

			if (player->potioneffects->containsKey(PotionType::Haste)) {
				dmg *= 2;
			}
		}

		health -= dmg;
		level->add(new TextParticle(u""_s + dmg, x, y, Color::get(-1, 200, 300, 400)));
		if (health <= 0) {
			level->remove(this);
			Sound::play(u"death"_s);
			player->addScore(500);
		}

		return true;
	}

	if (instanceOf<PowerGloveItem>(item) && Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		level->remove(this);
		if (!(instanceOf<PowerGloveItem>(player->activeItem))) {
			player->getLevel()->dropItem(player->x, player->y, player->activeItem);
		}
		player->activeItem = new FurnitureItem(this);
		return true;
	}

	if (item == nullptr) {
		return use(player);
	}

	return false;
}

bool Spawner::use(Player* player) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s) && instanceOf<EnemyMob>(mob)) {
		lvl++;
		if (lvl > maxMobLevel) {
			lvl = 1;
		}
		try {
			EnemyMob* newmob = cast<EnemyMob>(Class::of(mob)->newInstance(lvl));
			initMob(newmob);
		} catch (Exception* ex) {
			(void)ex;
			ex->printStackTrace();
		}
		return true;
	}

	return false;
}

Furniture* Spawner::copy() {
	return new Spawner(mob);
}

} // namespace minicraft
