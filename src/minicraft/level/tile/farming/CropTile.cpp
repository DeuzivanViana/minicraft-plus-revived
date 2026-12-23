#include "minicraft/level/tile/farming/CropTile.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/Particle.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/level/tile/farming/FarmTile.h"

namespace minicraft {

SpriteLinker::LinkedSprite* CropTile::particleSprite = nullptr;

void CropTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	FarmTile::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	particleSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"glint"_s);
}

CropTile::CropTile(String name, String seed) : FarmTile(name, (SpriteAnimation*)nullptr) {
	this->seed = seed;
}

bool CropTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	harvest(level, x, y, source);
	return true;
}

bool CropTile::tick(Level* level, int xt, int yt) {
	int data = level->getData(xt, yt);
	int moisture = data & 7;
	bool successful = false;
	if (Arrays::stream<Tile*>(level->getAreaTiles(xt, yt, 4))->anyMatch(lambda<Predicate<Tile*>>([=, this](Tile* t) -> bool {
			return instanceOf<WaterTile>(t);
		}))) {                                          // Contains water.
		if (moisture < 7 && random->nextInt(10) == 0) { // hydrating
			level->setData(xt, yt, data = (data & ~7) + moisture++);
			successful = true;
		}
	} else if (moisture > 0 && random->nextInt(10) == 0) { // drying
		level->setData(xt, yt, data = (data & ~7) + moisture--);
		successful = true;
	}

	int fertilization = getFertilization(data);
	int stage = (data >> 3) & maxAge;
	if (stage < maxAge) {
		double points = moisture > 0 ? 4 : 2;
		for (int i = -1; i < 2; i++) {
			for (int j = -1; j < 2; j++) {
				Tile* t = level->getTile(xt + i, yt + j);
				if ((i != 0 || j != 0) && instanceOf<FarmTile>(t)) {
					points += (level->getData(xt + i, yt + j) & 7) > 0 ? 0.75 : 0.25;
				}
			}
		}

		// Checking whether the target direction has targeted the same CropTile
		bool up = level->getTile(xt, yt - 1) == this;
		bool down = level->getTile(xt, yt + 1) == this;
		bool left = level->getTile(xt - 1, yt) == this;
		bool right = level->getTile(xt + 1, yt) == this;
		bool upLeft = level->getTile(xt - 1, yt - 1) == this;
		bool downLeft = level->getTile(xt - 1, yt + 1) == this;
		bool upRight = level->getTile(xt + 1, yt - 1) == this;
		bool downRight = level->getTile(xt + 1, yt + 1) == this;
		if (up && down && left && right && upLeft && downLeft && upRight && downRight) {
			points /= 2;
		} else {
			if (up && down && left && right) {
				points *= 0.75;
			}
			if ((up && ((down && (left || right)) || (left && right))) || (down && left && right)) {
				// Either 3 of 4 directions.
				points *= 0.85;
			}
			if ((upLeft && (downRight || downLeft || upRight)) || (downLeft && (upRight || downRight)) || (upRight && downRight)) {
				// Either 2 of 4 directions.
				points *= 0.9;
			}
			if (upLeft) {
				points *= 0.98125;
			}
			if (downLeft) {
				points *= 0.98125;
			}
			if (upRight) {
				points *= 0.98125;
			}
			if (downRight) {
				points *= 0.98125;
			}
		}

		if (random->nextInt(toInt(100 / points) + 1) < (fertilization / 30 + 1)) {
			// fertilization >= 0
			level->setData(xt, yt, data = (data & ~(maxAge << 3)) + ((stage + 1) << 3));
		} // Incrementing the stage by 1.
		successful = true;
	}

	if (fertilization > 0) {
		level->setData(xt, yt, (data & (7 + (maxAge << 3))) + (shl(fertilization - 1, 3 + (maxAge + 1) / 2)));
		successful = true;
	}

	return successful;
}

bool CropTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<StackableItem>(item) && item->getName().equalsIgnoreCase(u"Fertilizer"_s)) {
		cast<StackableItem>(item)->count--;
		Random* random = new Random();
		for (int i = 0; i < 2; ++i) {
			double x = (double)xt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
			double y = (double)yt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
			level->add(new Particle(toInt(x), toInt(y), 120 + random->nextInt(21) - 40, particleSprite));
		}
		int fertilization = getFertilization(level->getData(xt, yt));
		if (fertilization < 100) { // More fertilization, lower the buffer is applied.
			fertilize(level, xt, yt, 40);
		} else if (fertilization < 200) {
			fertilize(level, xt, yt, 30);
		} else if (fertilization < 300) {
			fertilize(level, xt, yt, 25);
		} else if (fertilization < 400) {
			fertilize(level, xt, yt, 20);
		} else {
			fertilize(level, xt, yt, 10);
		}

		return true;
	}

	return FarmTile::interact(level, xt, yt, player, item, attackDir);
}

void CropTile::harvest(Level* level, int x, int y, Entity* entity) {
	int data = level->getData(x, y);
	int age = (data >> 3) & maxAge;

	if (seed != nullptr) {
		level->dropItem(x * 16 + 8, y * 16 + 8, 1, Array<Item*> {Items::get(seed)});
	}

	if (age == maxAge) {
		level->dropItem(x * 16 + 8, y * 16 + 8, random->nextInt(3) + 2, Array<Item*> {Items::get(name)});
	} else if (seed == nullptr) {
		level->dropItem(x * 16 + 8, y * 16 + 8, 1, Array<Item*> {Items::get(name)});
	}

	if (age == maxAge && instanceOf<Player>(entity)) {
		cast<Player>(entity)->addScore(random->nextInt(5) + 1);
	}

	// Play sound.
	Sound::play(u"monsterhurt"_s);

	level->setTile(x, y, Tiles::get(u"farmland"_s), data & 7);
}

int CropTile::getFertilization(int data) {
	return shr(data, 3 + (maxAge + 1) / 2);
}

void CropTile::fertilize(Level* level, int x, int y, int amount) {
	int data = level->getData(x, y);
	int fertilization = getFertilization(data);
	fertilization += amount;
	if (fertilization < 0) {
		fertilization = 0;
	}
	if (fertilization > 511) {
		fertilization = 511;
	} // The maximum possible value to be reached.
	// If this value exceeds 511, the final value would be greater than the hard maximum value that short can be.
	level->setData(x, y, (data & (7 + (maxAge << 3))) + (shl(fertilization, 3 + (maxAge + 1) / 2)));
}

} // namespace minicraft
