#include "minicraft/level/Level.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/PassiveMob.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/Structure.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/TorchTile.h"
#include "minicraft/level/tile/TreeTile.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModLand.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/util/Logging.h"
#include "minicraft/util/MyUtils.h"

namespace minicraft {

Array<String> Level::levelNames;
Comparator<Entity*>* Level::spriteSorter = nullptr;

void Level::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	levelNames = Array<String> {u"Sky"_s, u"Surface"_s, u"Iron"_s, u"Gold"_s, u"Lava"_s, u"Dungeon"_s};
	spriteSorter = Comparator<Entity*>::comparingInt(new CustomToIntFunction());
}

String Level::getLevelName(int depth) {
	return levelNames[-1 * depth + 1];
}

String Level::getDepthString(int depth) {
	return Localization::getLocalized(
		u"minicraft.displays.loading.message.level"_s, Array<Object*> {depth < 0 ? (Object*)box(u"B"_s + (-depth)) : (Object*)box(depth)});
}

Array<Entity*> Level::getEntitiesToSave() {
	Array<Entity*> allEntities = newArray<Entity*>(entities->size() + entitiesToAdd->size());
	Array<Entity*> toAdd = entitiesToAdd->toArray(newArray<Entity*>(0));
	Array<Entity*> current = getEntityArray();
	System::arraycopy(current, 0, allEntities, 0, current.length);
	System::arraycopy(toAdd, 0, allEntities, current.length, toAdd.length);

	return allEntities;
}

void Level::printLevelLoc(String prefix, int x, int y) {
	printLevelLoc(prefix, x, y, u""_s);
}

void Level::printLevelLoc(String prefix, int x, int y, String suffix) {
	String levelName = getLevelName(depth);

	Logging::WORLDNAMED->info(u"{} on {} level ({}, {}){}"_s, Array<Object*> {box(prefix), box(levelName), box(x), box(y), box(suffix)});
}

void Level::printTileLocs(Tile* t) {
	for (Point* p : *chunkManager->getAllChunks()) {
		for (int x = p->x * ChunkManager::CHUNK_SIZE; x < (p->x + 1) * ChunkManager::CHUNK_SIZE; x++) {
			for (int y = p->y * ChunkManager::CHUNK_SIZE; y < (p->y + 1) * ChunkManager::CHUNK_SIZE; y++) {
				if (getTile(x, y)->id == t->id) {
					printLevelLoc(t->name, x, y);
				}
			}
		}
	}
}

void Level::printEntityLocs(Class* c) {
	int numfound = 0;
	for (Entity* entity : getEntityArray()) {
		if (c->isAssignableFrom(Class::of(entity))) {
			printLevelLoc(entity->toString(), entity->x >> 4, entity->y >> 4);
			numfound++;
		}
	}

	Logging::WORLDNAMED->info(box(u"Found "_s + numfound + u" entities in level of depth "_s + depth));
}

void Level::updateMobCap() {
	maxMobCount = 150 + 150 * Settings::getIdx(u"diff"_s);
	if (depth == 1) {
		maxMobCount /= 2;
	}
	if (depth == 0 || depth == -4 || depth == -5) {
		maxMobCount = maxMobCount * 2 / 3;
	}
	maxMobCount = Math::max(1, maxMobCount * ModRules::get().creatureLimit / 100); // Others are divided by it.
}

Level::Level(int w, int h, int64_t seed, int level, Level* parentLevel, bool makeWorld) {
	entityLock = new Object();
	entities = Collections::synchronizedSet(new HashSet<Entity*>());
	players = Collections::synchronizedSet(new HashSet<Player*>());
	entitiesToAdd = new ArrayList<Entity*>();
	entitiesToRemove = new ArrayList<Entity*>();
	depth = level;
	this->w = w;
	this->h = h;
	this->seed = seed;
	this->parentLevel = parentLevel;
	if (parentLevel != nullptr) {
		parentLevel->childLevel = this;
	}
	random = new Random(seed);
	Array<Array<int16_t>> maps; // Multidimensional array (an array within a array), used for the map

	treeTypes = newArray<TreeTile::TreeType*>(w * h);
	{
		LevelGen* noise1 = new LevelGen(w, h, 32);
		LevelGen* noise2 = new LevelGen(w, h, 32);
		Array<TreeTile::TreeType*> types = TreeTile::TreeType::values();
		for (int y = 0; y < h; y++) {     // Loop through height
			for (int x = 0; x < w; x++) { // Loop through width
				// Randomly selecting a tree type.
				int i = x + y * w;
				double val = Math::abs(noise1->values[i] - noise2->values[i]) * 3 - 2;
				// This calculates a sort of distance based on the current coordinate.
				double xd = x / (w - 1.0) * 2 - 1;
				double yd = y / (h - 1.0) * 2 - 1;
				if (xd < 0) {
					xd = -xd;
				}
				if (yd < 0) {
					yd = -yd;
				}
				double dist = Math::max(xd, yd);
				dist = dist * dist * dist * dist;
				dist = dist * dist * dist * dist;
				val += 1 - dist * 20;
				val += 1.5; // Assuming the range of value is from 0 to 2.
				val *= types.length / 2.0;
				val += 1; // Incrementing index.
				// The original val mainly falls in small interval instead of averagely.
				val = 1.0 / (3 * types.length) * Math::pow(val - 5, 2); // Quadratically bloating the value.
				int idx = (int)Math::round(val - 1);                    // Decrementing index.
				treeTypes[x + y * w] = (idx >= types.length || idx < 0) ? TreeTile::TreeType::OAK : types[idx];
				// Oak by default.
			}
		}
	}

	if (level != -4 && level != 0) {
		monsterDensity = 8;
	}

	updateMobCap();

	if (!makeWorld) {
		chunkManager = new ChunkManager();
		return;
	}

	Logging::WORLD->debug(box(u"Making level "_s + level + u"..."_s));

	chunkManager = LevelGen::createAndValidateMap(w, h, level, seed);
	if (chunkManager == nullptr) {
		Logging::WORLD->error(box(u"Level generation: Returned chunks array is null"_s));
		return;
	}

	if (level < 0) {
		generateSpawnerStructures();
	}

	if (level == 0) {
		generateVillages();
	}

	if (level == -4) {
		generateDungeonStructures();
	}

	if (parentLevel != nullptr) {         // If the level above this one is not null (aka, if this isn't a sky level)
		for (int y = 0; y < h; y++) {     // Loop through height
			for (int x = 0; x < w; x++) { // Loop through width
				if (parentLevel->getTile(x, y)
					== Tiles::get(u"Stairs Down"_s)) {            // If the tile in the level above the current one is a stairs down then...
					if (level == -4) {                            /// Make the obsidian wall formation around the stair in the dungeon level
						Structure::dungeonGate->draw(this, x, y); // Te gate should not intersect with the boss room.
						Structure::dungeonBossRoom->draw(this, w / 2, h / 2); // Generating the boss room at the center.
					} else if (level == 0) {                                  // Surface
						Logging::WORLD->trace(box(u"Setting tiles around "_s + x + u","_s + y + u" to hard rock"_s));
						setAreaTiles(x, y, 1, Tiles::get(u"Hard Rock"_s), 0); // surround the sky stairs with hard rock
					} else {
						// Any other level, the up-stairs should have dirt on all sides.
						setAreaTiles(x, y, 1, Tiles::get(u"dirt"_s), 0);
					}

					setTile(x, y, Tiles::get(u"Stairs Up"_s)); // Set a stairs up tile in the same position on the current level
				}
			}
		}
	} else { // This is a sky level
		bool placedHouse = false;
		while (!placedHouse) {
			int x = random->nextInt(this->w - 7);
			int y = random->nextInt(this->h - 5);

			if (this->getTile(x - 3, y - 2) == Tiles::get(u"Cloud"_s) && this->getTile(x + 3, y - 2) == Tiles::get(u"Cloud"_s)) {
				if (this->getTile(x - 3, y + 2) == Tiles::get(u"Cloud"_s) && this->getTile(x + 3, y + 2) == Tiles::get(u"Cloud"_s)) {
					Structure::airWizardHouse->draw(this, x, y);

					placedHouse = true;
				}
			}
		}
	}

	checkChestCount(false);

	checkAirWizard();

	if (Logging::logLevel) {
		printTileLocs(Tiles::get(u"Stairs Down"_s));
	}
}

Level::Level(int w, int h, int level, Level* parentLevel, bool makeWorld) : Level(w, h, (int64_t)0, level, parentLevel, makeWorld) {}

Level::Level(int w, int h, int level, Level* parentLevel) : Level(w, h, level, parentLevel, true) {}

int64_t Level::getSeed() {
	return seed;
}

ChunkManager* Level::genStructuresToMap(ChunkManager* map, Level* level) {
	level->chunkManager = map;

	if (level->depth < 0) {
		level->generateSpawnerStructures();
	}

	if (level->depth == 0) {
		level->generateVillages();
	}
	if (level->parentLevel != nullptr) {         // If the level above this one is not null (aka, if this isn't a sky level)
		for (int y = 0; y < level->h; y++) {     // Loop through height
			for (int x = 0; x < level->w; x++) { // Loop through width
				if (level->parentLevel->getTile(x, y)
					== Tiles::get(u"Stairs Down"_s)) { // If the tile in the level above the current one is a stairs down then...
					if (level->depth == -4) {          /// Make the obsidian wall formation around the stair in the dungeon level
						level->generateDungeonStructures();
						Structure::dungeonGate->draw(level, x, y); // Te gate should not intersect with the boss room.
						Structure::dungeonBossRoom->draw(level, level->w / 2, level->h / 2); // Generating the boss room at the center.
					} else if (level->depth == 0) {                                          // Surface
						Logging::WORLD->trace(box(u"Setting tiles around "_s + x + u","_s + y + u" to hard rock"_s));
						level->setAreaTiles(x, y, 1, Tiles::get(u"Hard Rock"_s), 0); // surround the sky stairs with hard rock
					} else {
						// Any other level, the up-stairs should have dirt on all sides.
						level->setAreaTiles(x, y, 1, Tiles::get(u"dirt"_s), 0);
					}

					level->setTile(x, y, Tiles::get(u"Stairs Up"_s)); // Set a stairs up tile in the same position on the current level
				}
			}
		}
	} else { // This is a sky level
		bool placedHouse = false;
		while (!placedHouse) {
			int x = level->random->nextInt(level->w - 7);
			int y = level->random->nextInt(level->h - 5);

			if (level->getTile(x - 3, y - 2) == Tiles::get(u"Cloud"_s) && level->getTile(x + 3, y - 2) == Tiles::get(u"Cloud"_s)) {
				if (level->getTile(x - 3, y + 2) == Tiles::get(u"Cloud"_s) && level->getTile(x + 3, y + 2) == Tiles::get(u"Cloud"_s)) {
					Structure::airWizardHouse->draw(level, x, y);

					placedHouse = true;
				}
			}
		}
	}
	return level->chunkManager;
}

void Level::checkAirWizard() {
	checkAirWizard(true);
}

void Level::checkAirWizard(bool check) {
	if (depth == 1 && !AirWizard::beaten) { // Add the airwizard to the surface

		bool found = false;
		if (check) {
			for (Entity* e : *entitiesToAdd) {
				if (instanceOf<AirWizard>(e)) {
					found = true;
					break;
				}
			}
			for (Entity* e : *entities) {
				if (instanceOf<AirWizard>(e)) {
					found = true;
					break;
				}
			}
		}

		if (!found) {
			AirWizard* aw = new AirWizard();
			add(aw, w / 2, h / 2, true);
		}
	}
}

void Level::checkChestCount() {
	checkChestCount(true);
}

void Level::checkChestCount(bool check) {
	// If the level is the dungeon, and we're not just loading the world...
	if (depth != -4) {
		return;
	}

	int numChests = 0;

	if (check) {
		for (Entity* e : *entitiesToAdd) {
			if (instanceOf<DungeonChest>(e)) {
				numChests++;
			}
		}
		for (Entity* e : *entities) {
			if (instanceOf<DungeonChest>(e)) {
				numChests++;
			}
		}
		Logging::WORLDNAMED->debug(box(u"Found "_s + numChests + u" chests."_s));
	}

	/// Make DungeonChests!
	for (int i = numChests; i < 10 * (w / 128); i++) {
		DungeonChest* d = new DungeonChest(random);
		bool addedchest = false;
		while (!addedchest) { // Keep running until we successfully add a DungeonChest

			// Pick a random tile:
			int x2 = random->nextInt(w);
			int y2 = random->nextInt(h);
			if (getTile(x2, y2) == Tiles::get(u"Grass"_s)) {
				if (random->nextBoolean()) { // x-axis
					for (int s = x2; s < w - s; s++) {
						if (getTile(s, y2) == Tiles::get(u"Obsidian Wall"_s) || getTile(s, y2) == Tiles::get(u"Ornate Obsidian"_s)) {
							d->x = s * 20 - 16;
							d->y = y2 * 24 - 14;
						}
					}
				} else { // y-axis
					for (int s = y2; s < h - s; s++) {
						if (getTile(x2, s) == Tiles::get(u"Obsidian Wall"_s) || getTile(x2, s) == Tiles::get(u"Ornate Obsidian"_s)) {
							d->x = x2 * 23 - 14;
							d->y = s * 21 - 16;
						}
					}
				}
				if (d->x == 0 && d->y == 0) {
					d->x = (x2 << 4) - 8;
					d->y = (y2 << 4) - 8;
				}

				// Target place may not exist a dungeon chest
				if (!getEntitiesInTiles(d->x >> 4, d->y >> 4, 0, true, Array<Class*> {Class::of<DungeonChest>()})->isEmpty()) {
					continue;
				}
				// If target place is blocking wall, remove it
				if (getTile(d->x >> 4, d->y >> 4) == Tiles::get(u"Obsidian Wall"_s)) {
					setTile(d->x >> 4, d->y >> 4, Tiles::get(u"Raw Obsidian"_s));
				}

				add(d);
				chestCount++;
				addedchest = true;
			}
		}
	}
}

void Level::tickEntity(Entity* entity) {
	if (entity == nullptr) {
		return;
	}

	if (!entity->isRemoved()) {
		entity->handleDespawn();
	}
	if (entity->isRemoved()) {
		remove(entity);
		return;
	}

	if (!instanceOf<Player>(entity)) { // Players are ticked separately, with their input.
		entity->tick(); /// The main entity tick call.
	}

	if (entity->isRemoved() || entity->getLevel() != this) {
		remove(entity);
	}
}

void Level::tick(bool fullTick) {
	int count = 0;

	while (entitiesToAdd->size() > 0) {
		Entity* entity = entitiesToAdd->get(0);
		bool inLevel = entities->contains(entity);

		if (!inLevel) {
			if (Logging::logLevel) {
				printEntityStatus(u"Adding "_s, entity, Array<String> {u"furniture.DungeonChest"_s, u"mob.AirWizard"_s, u"mob.Player"_s});
			}

			{
				SynchronizedLock lock;

				entities->add(entity);
				if (instanceOf<Player>(entity)) {
					players->add(cast<Player>(entity));
				}
			}
		}

		entitiesToAdd->removeElement(entity);
	}

	if (fullTick) {
		// This prevents any entity (or tile) tick action from happening on a server level with no players.

		for (Player* player : *players) {
			for (int i = 0; i < 10;
				i++) { // remain using tick rate based on W and H, TODO: add tickrate constant (or variable) when removing w and h, currently tick 10 tiles in surrounding chunks
				int xt = (random->nextInt(ChunkManager::CHUNK_SIZE * 2) - ChunkManager::CHUNK_SIZE) + player->x >> 4;
				int yt = (random->nextInt(ChunkManager::CHUNK_SIZE * 2) - ChunkManager::CHUNK_SIZE) + player->y >> 4;
				if (isGenerated(xt, yt)) {
					getTile(xt, yt)->tick(this, xt, yt);
				}
			}
		}

		// Entity loop
		for (Entity* e : *entities) {
			tickEntity(e);
			if (instanceOf<Mob>(e)) {
				count++;
			}
		}
	}

	while (entitiesToRemove->size() > 0) {
		Entity* entity = entitiesToRemove->get(0);

		if (Logging::logLevel) {
			printEntityStatus(u"Removing "_s, entity, Array<String> {u"mob.Player"_s});
		}

		entity->remove(this); // This will safely fail if the entity's level doesn't match this one.
		{
			SynchronizedLock lock;

			entities->removeElement(entity);
		}

		if (instanceOf<Player>(entity)) {
			players->removeElement(entity);
		}
		entitiesToRemove->removeElement(entity);
	}

	mobCount = count;

	if (fullTick && count < maxMobCount) {
		trySpawn();
	}
}

void Level::loadChunksAround(int tileX, int tileY) {
	// Update all chunks up to 3 chunks away from the player to make sure they are loaded
	int cX = Math::floorDiv(tileX, ChunkManager::CHUNK_SIZE);
	int cY = Math::floorDiv(tileY, ChunkManager::CHUNK_SIZE);
	ChunkGenerator::publish();
	ChunkGenerator::setFocus(cX, cY, Host::getCurrentPlace());

	int64_t start = System::nanoTime();
	for (int distance = 0; distance <= LOAD_DISTANCE; distance++) { // The nearest ones first
		for (int x = cX - distance; x <= cX + distance; x++) {
			for (int y = cY - distance; y <= cY + distance; y++) {
				if (Math::max(Math::abs(x - cX), Math::abs(y - cY)) != distance
					|| chunkManager->getChunkStage(x, y) == ChunkManager::CHUNK_STAGE_DONE) {
					continue;
				}
				// The parent uses the seed of this level, like the original.
				ChunkGenerator::request(chunkManager, x, y, depth, seed);
				if (parentLevel != nullptr) {
					ChunkGenerator::request(parentLevel->chunkManager, x, y, parentLevel->depth, seed);
				}
				if (System::nanoTime() - start < MAX_LINK_TIME && canLinkChunk(x, y, cX, cY)) {
					linkChunk(x, y);
				}
			}
		}
	}
}

bool Level::isGenerated(int tileX, int tileY) {
	return chunkManager->getChunkStage(Math::floorDiv(tileX, ChunkManager::CHUNK_SIZE), Math::floorDiv(tileY, ChunkManager::CHUNK_SIZE))
		== ChunkManager::CHUNK_STAGE_DONE;
}

bool Level::isAreaReady(int tileX, int tileY) {
	int size = ChunkManager::CHUNK_SIZE;
	for (int x = Math::floorDiv(tileX - 24, size); x <= Math::floorDiv(tileX + 24, size); x++) {
		for (int y = Math::floorDiv(tileY - 16, size); y <= Math::floorDiv(tileY + 16, size); y++) {
			if (chunkManager->getChunkStage(x, y) != ChunkManager::CHUNK_STAGE_DONE) {
				return false;
			}
		}
	}
	return true;
}

bool Level::canLinkChunk(int x, int y, int centerX, int centerY) {
	if (parentLevel != nullptr && parentLevel->chunkManager->getChunkStage(x, y) < ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS) {
		return false;
	}
	// What surrounds the stairs can reach the next chunks. It would be lost if they were generated later.
	for (int i = Math::max(x - 1, centerX - LOAD_DISTANCE); i <= Math::min(x + 1, centerX + LOAD_DISTANCE); i++) {
		for (int j = Math::max(y - 1, centerY - LOAD_DISTANCE); j <= Math::min(y + 1, centerY + LOAD_DISTANCE); j++) {
			if (chunkManager->getChunkStage(i, j) < ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS) {
				return false;
			}
		}
	}
	return true;
}

void Level::linkChunk(int x, int y) {
	if (parentLevel != nullptr) {
		linkStairs(x, y, true);
	}
	// Normally the lower chunk made this one. In a world that was loaded, it can be alone.
	if (childLevel != nullptr && childLevel->chunkManager->getChunkStage(x, y) == ChunkManager::CHUNK_STAGE_DONE) {
		childLevel->linkStairs(x, y, false);
	}
	chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_DONE);
	ModLand::furnish(this, chunkManager->getChunk(x, y));
}

void Level::repairStairs(int tileX, int tileY) {
	linkStairs(Math::floorDiv(tileX, ChunkManager::CHUNK_SIZE), Math::floorDiv(tileY, ChunkManager::CHUNK_SIZE), false);
}

void Level::linkStairs(int x, int y, bool isNew) {
	int S = ChunkManager::CHUNK_SIZE;
	Tile* stairsUp = Tiles::get(u"Stairs Up"_s);
	Tile* stairsDown = Tiles::get(u"Stairs Down"_s);
	for (int i = x * S; i < x * S + S; i++) {
		for (int j = y * S; j < y * S + S; j++) {
			bool isUp = getTile(i, j) == stairsUp;
			if (parentLevel->getTile(i, j) == stairsDown) { // If the tile in the level above the current one is a stairs down then...
				if (isUp && !isNew) {
					continue;
				}
				if (depth == -4) {                            /// Make the obsidian wall formation around the stair in the dungeon level
					Structure::dungeonGate->draw(this, i, j); // Te gate should not intersect with the boss room.
					Structure::dungeonBossRoom->draw(this, w / 2, h / 2); // Generating the boss room at the center.
				} else if (depth == 0) {                                  // Surface
					Logging::WORLD->trace(box(u"Setting tiles around "_s + i + u","_s + j + u" to hard rock"_s));
					setAreaTiles(i, j, 1, Tiles::get(u"Hard Rock"_s), 0); // surround the sky stairs with hard rock
				} else {
					// Any other level, the up-stairs should have dirt on all sides.
					setAreaTiles(i, j, 1, Tiles::get(u"dirt"_s), 0);
				}

				setTile(i, j, stairsUp); // Set a stairs up tile in the same position on the current level
			} else if (isUp) {
				parentLevel->setTile(i, j, stairsDown);
			}
		}
	}
}

bool Level::entityNearPlayer(Entity* entity) {
	for (Player* player : *players) {
		if (Math::abs(player->x - entity->x) < 128 && Math::abs(player->y - entity->y) < 76) {
			return true;
		}
	}
	return false;
}

double Level::distanceOfClosestPlayer(Entity* entity) {
	double distance = Math::hypot(w, h);
	for (Player* player : *players) {
		double d = Math::hypot(Math::abs(entity->x - player->x), Math::abs(entity->y - player->y));
		if (d < distance) {
			distance = d;
		}
	}

	return distance;
}

void Level::printEntityStatus(String entityMessage, Entity* entity, Array<String> searching) {
	// "searching" can contain any number of class names I want to print when found.
	String clazz = Class::of(entity)->getCanonicalName();
	clazz = clazz.substring(clazz.lastIndexOf(u"."_s) + 1);
	for (String search : searching) {
		try {
			if (Class::forName(u"minicraft.entity."_s + search)->isAssignableFrom(Class::of(entity))) {
				printLevelLoc(entityMessage + clazz, entity->x >> 4, entity->y >> 4, u": "_s + entity);
				break;
			}
		} catch (ClassNotFoundException* ex) {
			(void)ex;
			ex->printStackTrace();
		}
	}
}

void Level::dropItem(int x, int y, int mincount, int maxcount, Array<Item*> items) {
	dropItem(x, y, mincount + random->nextInt(maxcount - mincount + 1), items);
}

void Level::dropItem(int x, int y, int count, Array<Item*> items) {
	for (int i = 0; i < count; i++) {
		dropItem(x, y, items);
	}
}

void Level::dropItem(int x, int y, Array<Item*> items) {
	for (Item* i : items) {
		dropItem(x, y, i);
	}
}

ItemEntity* Level::dropItem(int x, int y, Item* i) {
	int ranx = 0;
	int rany = 0;

	do {
		ranx = x + random->nextInt(11) - 5;
		rany = y + random->nextInt(11) - 5;
	} while (ranx >> 4 != x >> 4 || rany >> 4 != y >> 4);
	ItemEntity* ie = new ItemEntity(i, ranx, rany);
	add(ie);
	return ie;
}

void Level::renderBackground(Screen* screen, int xScroll, int yScroll) {
	int xo = xScroll >> 4; // Latches to the nearest tile coordinate
	int yo = yScroll >> 4;
	int w = (Screen::w + 15) >> 4; // Phones can show a part of a tile more than whole ones.
	int h = (Screen::h + 15) >> 4;
	screen->setOffset(xScroll, yScroll);
	for (int y = yo; y <= h + yo; y++) {
		for (int x = xo; x <= w + xo; x++) {
			getTile(x, y)->render(screen, this, x, y);
		}
	}
	screen->setOffset(0, 0);
}

void Level::renderSprites(Screen* screen, int xScroll, int yScroll) {
	int xo = xScroll >> 4; // Latches to the nearest tile coordinate
	int yo = yScroll >> 4;
	int w = (Screen::w + 15) >> 4;
	int h = (Screen::h + 15) >> 4;

	screen->setOffset(xScroll, yScroll);
	sortAndRender(screen, getEntitiesInTiles(xo - 1, yo - 1, xo + w + 1, yo + h + 1));

	screen->setOffset(0, 0);
}

void Level::renderLight(Screen* screen, int xScroll, int yScroll, int brightness) {
	int xo = xScroll >> 4;
	int yo = yScroll >> 4;
	int w = (Screen::w + 15) >> 4;
	int h = (Screen::h + 15) >> 4;

	screen->setOffset(xScroll, yScroll);

	// this specifies the maximum radius that the game will stop rendering the light from the source object once off screen
	int r = 8;

	List<Entity*>* entities = getEntitiesInTiles(xo - r, yo - r, w + xo + r, h + yo + r);
	for (Entity* e : *entities) {
		int lr = e->getLightRadius();
		if (lr > 0) {
			screen->renderLight(e->x - 1, e->y - 4, lr * brightness);
		}
	}

	for (int y = yo - r; y <= h + yo + r; y++) {
		for (int x = xo - r; x <= w + xo + r; x++) {
			if (x < 0 || y < 0 || x >= this->w || y >= this->h) {
				continue;
			}

			int lr = getTile(x, y)->getLightRadius(this, x, y);
			if (lr > 0) {
				screen->renderLight((x << 4) + 8, (y << 4) + 8, lr * brightness);
			}
		}
	}
	screen->setOffset(0, 0);
}

void Level::sortAndRender(Screen* screen, List<Entity*>* list) {
	list->sort(spriteSorter);
	for (Entity* e : *list) {
		if (e->getLevel() == this && !e->isRemoved()) {
			e->render(screen);
		} else {
			remove(e);
		}
	}
}

TreeTile::TreeType* Level::getTreeType(int x, int y) {
	LevelGen* noise1 = new LevelGen(x, y, 1, 1, 32, -1);
	LevelGen* noise2 = new LevelGen(x, y, 1, 1, 32, -2);

	int idx = (int)Math::round(Math::abs(noise1->values[0] - noise2->values[0]) * 3 - 2);
	return (idx >= TreeTile::TreeType::values().length || idx < 0) ? TreeTile::TreeType::OAK : TreeTile::TreeType::values()[idx];
}

Tile* Level::getTile(int x, int y) {
	return chunkManager->getTile(x, y);
}

void Level::setTile(int x, int y, String tilewithdata) {
	if (!tilewithdata.contains(u"_"_s)) {
		setTile(x, y, Tiles::get(tilewithdata));
		return;
	}
	String name = tilewithdata.substring(0, tilewithdata.indexOf(u"_"_s));
	int data = Tiles::get(name)->getData(tilewithdata.substring(name.length() + 1));
	setTile(x, y, Tiles::get(name), data);
}

void Level::setTile(int x, int y, Tile* t) {
	setTile(x, y, t, t->getDefaultData());
}

void Level::setTile(int x, int y, Tile* t, int dataVal) {
	chunkManager->setTile(x, y, t, dataVal);
	getTile(x, y)->onTileSet(this, x, y);
}

int Level::getData(int x, int y) {
	return chunkManager->getData(x, y);
}

void Level::setData(int x, int y, int val) {
	chunkManager->setData(x, y, val);
}

void Level::add(Entity* e) {
	if (e == nullptr) {
		return;
	}
	add(e, e->x, e->y);
}

void Level::add(Entity* entity, int x, int y) {
	add(entity, x, y, false);
}

void Level::add(Entity* entity, int x, int y, bool tileCoords) {
	if (entity == nullptr) {
		return;
	}
	if (tileCoords) {
		x = (x << 4) + 8;
		y = (y << 4) + 8;
	}
	entity->setLevel(this, x, y);

	entitiesToRemove->removeElement(entity); // To make sure the most recent request is satisfied.
	if (!entitiesToAdd->contains(entity)) {
		entitiesToAdd->add(entity);
	}
}

void Level::remove(Entity* e) {
	entitiesToAdd->removeElement(e);
	if (!entitiesToRemove->contains(e)) {
		entitiesToRemove->add(e);
	}
}

void Level::trySpawn() {
	int spawnSkipChance = toInt(MOB_SPAWN_FACTOR * Math::pow(mobCount, 2) / Math::pow(maxMobCount, 2));
	if (spawnSkipChance > 0 && random->nextInt(spawnSkipChance) != 0) {
		return;
	} // Hopefully will make mobs spawn a lot slower.

	bool spawned = false;
	for (Player* player : *players) {
		assert(player->getLevel()->depth == depth);
		int lvl = -MyUtils::clamp(player->getLevel()->depth, -4, 0);
		for (int i = 0; i < 30 && !spawned; i++) {
			int rnd = random->nextInt(100);
			int nx = (random->nextInt(ChunkManager::CHUNK_SIZE * 2) - ChunkManager::CHUNK_SIZE) * 16 + player->x;
			int ny = (random->nextInt(ChunkManager::CHUNK_SIZE * 2) - ChunkManager::CHUNK_SIZE) * 16 + player->y;
			if (!isGenerated(nx >> 4, ny >> 4)) {
				continue;
			}

			//System.out.println("trySpawn on level " + depth + " of lvl " + lvl + " mob w/ rand " + rnd + " at tile " + nx + "," + ny);

			// Spawns the enemy mobs; first part prevents enemy mob spawn on surface on first day, more or less.
			if (((Updater::getTime() == Updater::Time::Night && Updater::pastDay1) || depth != 0) && EnemyMob::checkStartPos(this, nx, ny)
				&& !isLight(nx, ny)) { // if night or underground, with a valid tile and dim place, spawn an enemy mob.

				if (depth != -4) { // Normal mobs
					if (rnd <= 40) {
						add(new Slime(lvl), nx, ny);
					} else if (rnd <= 75) {
						add(new Zombie(lvl), nx, ny);
					} else if (rnd >= 85) {
						add(new Skeleton(lvl), nx, ny);
					} else {
						add(new Creeper(lvl), nx, ny);
					}
				} else { // Special dungeon mobs
					if (rnd <= 40) {
						add(new Snake(lvl), nx, ny);
					} else if (rnd <= 75) {
						add(new Knight(lvl), nx, ny);
					} else if (rnd >= 85) {
						add(new Snake(lvl), nx, ny);
					} else {
						add(new Knight(lvl), nx, ny);
					}
				}

				spawned = true;
				continue; // Only 1 mob is spawned at the same time.
			}

			if (depth == 0 && PassiveMob::checkStartPos(this, nx, ny)) {
				// Spawns the friendly mobs.
				if (rnd <= (Updater::getTime() == Updater::Time::Night ? 22 : 33)) {
					add(new Cow(), nx, ny);
				} else if (rnd >= 68) {
					add(new Pig(), nx, ny);
				} else { // Sheep spawning
					double colorRnd = random->nextDouble();
					if (colorRnd < 0.8) { // 80% for default color, i.e. white
						add(new Sheep(), nx, ny);
					} else if (colorRnd < 0.85) { // 5% for black
						add(new Sheep(DyeItem::DyeColor::BLACK), nx, ny);
					} else if (colorRnd < 0.9) { // 5% for gray
						add(new Sheep(DyeItem::DyeColor::GRAY), nx, ny);
					} else if (colorRnd < 0.95) { // 5% for light gray
						add(new Sheep(DyeItem::DyeColor::LIGHT_GRAY), nx, ny);
					} else if (colorRnd < 0.98) { // 3% for brown
						add(new Sheep(DyeItem::DyeColor::BROWN), nx, ny);
					} else { // 2% for pink
						add(new Sheep(DyeItem::DyeColor::PINK), nx, ny);
					}
				}

				spawned = true;
			}
		}
	}

	ModCreature::trySpawn(this);
}

void Level::removeAllEnemies() {
	for (Entity* e : getEntityArray()) {
		if (instanceOf<EnemyMob>(e)) {
			if (!(instanceOf<AirWizard>(e)) || Game::isMode(u"minicraft.settings.mode.creative"_s)) {
				// Don't remove the airwizard bosses! Unless in creative, since you can spawn more.
				e->remove();
			}
		}
	}
}

void Level::clearEntities() {
	entities->clear();
}

Array<Entity*> Level::getEntityArray() {
	Array<Entity*> entityArray;
	int index = 0;

	{
		SynchronizedLock lock;

		entityArray = newArray<Entity*>(entities->size());
		for (Entity* entity : *entities) {
			entityArray[index++] = entity;
		}
	}

	return entityArray;
}

List<Entity*>* Level::getEntitiesInTiles(int xt, int yt, int radius) {
	return getEntitiesInTiles(xt, yt, radius, false, Array<Class*>());
}

List<Entity*>* Level::getEntitiesInTiles(int xt, int yt, int radius, bool includeGiven, Array<Class*> entityClasses) {
	return getEntitiesInTiles(xt - radius, yt - radius, xt + radius, yt + radius, includeGiven, entityClasses);
}

List<Entity*>* Level::getEntitiesInTiles(int xt0, int yt0, int xt1, int yt1) {
	return getEntitiesInTiles(xt0, yt0, xt1, yt1, false, Array<Class*>());
}

List<Entity*>* Level::getEntitiesInTiles(int xt0, int yt0, int xt1, int yt1, bool includeGiven, Array<Class*> entityClasses) {
	List<Entity*>* contained = new ArrayList<Entity*>();
	for (Entity* e : getEntityArray()) {
		int xt = e->x >> 4;
		int yt = e->y >> 4;

		// Check if entity is in area.
		if (xt >= xt0 && xt <= xt1 && yt >= yt0 && yt <= yt1) {
			bool matches = false;

			// Look through all entity classes to see if they match the current entity we are at.
			for (int i = 0; !matches && i < entityClasses.length; i++) {
				// If the current entity and an entity class match.
				matches = entityClasses[i]->isAssignableFrom(Class::of(e));
			}

			// Add if the current entity matches an entity class and includeGiven is true.
			// If includeGiven is false, add if it doesn't match.
			if (matches == includeGiven) {
				contained->add(e);
			}
		}
	}

	return contained;
}

bool Level::isEntityOnTile(int x, int y) {
	for (Entity* e : getEntityArray()) {
		int xt = e->x >> 4;
		int yt = e->y >> 4;

		if (xt == x && yt == y) {
			return true;
		}
	}
	return false;
}

List<Entity*>* Level::getEntitiesInRect(Rectangle* area) {
	List<Entity*>* result = new ArrayList<Entity*>();
	for (Entity* e : getEntityArray()) {
		if (e->isTouching(area)) {
			result->add(e);
		}
	}
	return result;
}

List<Entity*>* Level::getEntitiesInRect(Predicate<Entity*>* filter, Rectangle* area) {
	List<Entity*>* result = new LinkedList<Entity*>();
	for (Entity* entity : *entities) {
		if (filter->test(entity) && entity->isTouching(area)) {
			result->add(entity);
		}
	}
	return result;
}

Array<Entity*> Level::getEntitiesOfClass(Class* targetClass) {
	ArrayList<Entity*>* matches = new ArrayList<Entity*>();
	for (Entity* e : getEntityArray()) {
		if (targetClass->isAssignableFrom(Class::of(e))) {
			matches->add(e);
		}
	}

	return matches->toArray(newArray<Entity*>(0));
}

Array<Player*> Level::getPlayers() {
	return players->toArray(newArray<Player*>(0));
}

Player* Level::getClosestPlayer(int x, int y) {
	Array<Player*> players = getPlayers();
	if (players.length == 0) {
		return nullptr;
	}

	Player* closest = players[0];
	int xd = closest->x - x;
	int yd = closest->y - y;
	for (int i = 1; i < players.length; i++) {
		int curxd = players[i]->x - x;
		int curyd = players[i]->y - y;
		if (xd * xd + yd * yd > curxd * curxd + curyd * curyd) {
			closest = players[i];
			xd = curxd;
			yd = curyd;
		}
	}

	return closest;
}

int Level::calculateMaxFrontClosestTile(
	int sgn, int d, int hitBoxLeft, int hitBoxRight, int hitBoxFront, BiPredicate<Integer, Integer>* frontTilePassableCheck) {
	int hitBoxFront1 = hitBoxFront + d; // After maximum movement
	int hitBoxLeftTile = hitBoxLeft >> 4;
	int hitBoxRightTile = hitBoxRight >> 4;
	int hitBoxFrontTile = hitBoxFront >> 4;
	int hitBoxFrontTile1 = hitBoxFront1 >> 4;
	int maxFrontTile = hitBoxFrontTile1; // Value for full tile movement
	// Skips the current tile by adding 1.
	for (int front = hitBoxFrontTile + sgn; sgn < 0 ? front >= hitBoxFrontTile1 : front <= hitBoxFrontTile1; front += sgn) {
		for (int horTile = hitBoxLeftTile; horTile <= hitBoxRightTile; horTile++) {
			if (!frontTilePassableCheck->test(Integer(front), Integer(horTile))) {
				maxFrontTile = front - sgn; // Rolls back a tile by subtracting 1.
				goto mainLoopBreak;         // Tile hit box check stops.
			}
		}
	}
mainLoopBreak:;

	return hitBoxFront
		   + (sgn > 0 ? Math::min(d, (maxFrontTile << 4) - hitBoxFront + (1 << 4) - 1) : Math::max(d, (maxFrontTile << 4) - hitBoxFront));
}

Array<Point*> Level::getAreaTilePositions(int x, int y, int r) {
	return getAreaTilePositions(x, y, r, r);
}

Array<Point*> Level::getAreaTilePositions(int x, int y, int rx, int ry) {
	ArrayList<Point*>* local = new ArrayList<Point*>();
	for (int yp = y - ry; yp <= y + ry; yp++) {
		for (int xp = x - rx; xp <= x + rx; xp++) {
			if (xp >= 0 && xp < w && yp >= 0 && yp < h) {
				local->add(new Point(xp, yp));
			}
		}
	}
	return local->toArray(newArray<Point*>(0));
}

Array<Tile*> Level::getAreaTiles(int x, int y, int r) {
	return getAreaTiles(x, y, r, r);
}

Array<Tile*> Level::getAreaTiles(int x, int y, int rx, int ry) {
	ArrayList<Tile*>* local = new ArrayList<Tile*>();

	for (Point* p : getAreaTilePositions(x, y, rx, ry)) {
		local->add(getTile(p->x, p->y));
	}

	return local->toArray(newArray<Tile*>(0));
}

void Level::setAreaTiles(int xt, int yt, int r, Tile* tile, int data) {
	setAreaTiles(xt, yt, r, tile, data, false);
}

void Level::setAreaTiles(int xt, int yt, int r, Tile* tile, int data, bool overwriteStairs) {
	for (int y = yt - r; y <= yt + r; y++) {
		for (int x = xt - r; x <= xt + r; x++) {
			if (overwriteStairs || (!getTile(x, y)->name.toLowerCase().contains(u"stairs"_s))) {
				setTile(x, y, tile, data);
			}
		}
	}
}

void Level::setAreaTiles(int xt, int yt, int r, Tile* tile, int data, Level::TileCheck* condition) {
	for (int y = yt - r; y <= yt + r; y++) {
		for (int x = xt - r; x <= xt + r; x++) {
			if (condition->check(getTile(x, y), x, y)) {
				setTile(x, y, tile, data);
			}
		}
	}
}

List<Point*>* Level::getMatchingTiles(Tile* search) {
	return getMatchingTiles(lambda<Level::TileCheck>([=, this](Tile* t, int x, int y) -> bool { return t->equals(search); }));
}

List<Point*>* Level::getMatchingTiles(Array<Tile*> search) {
	return getMatchingTiles(lambda<Level::TileCheck>([=, this](Tile* t, int x, int y) -> bool {
		for (Tile* poss : search) {
			if (t->equals(poss)) {
				return true;
			}
		}
		return false;
	}));
}

List<Point*>* Level::getMatchingTiles(Level::TileCheck* condition) {
	List<Point*>* matches = new ArrayList<Point*>();
	for (Point* p : *chunkManager->getAllChunks()) {
		for (int x = p->x * ChunkManager::CHUNK_SIZE; x < (p->x + 1) * ChunkManager::CHUNK_SIZE; x++) {
			for (int y = p->y * ChunkManager::CHUNK_SIZE; y < (p->y + 1) * ChunkManager::CHUNK_SIZE; y++) {
				if (condition->check(getTile(x, y), x, y)) {
					matches->add(new Point(x, y));
				}
			}
		}
	}

	return matches;
}

bool Level::isLight(int x, int y) {
	for (Tile* t : getAreaTiles(x, y, 3)) {
		if (instanceOf<TorchTile>(t)) {
			return true;
		}
	}
	for (Entity* e : *getEntitiesInRect(lambda<Predicate<Entity*>>([=, this](Entity* e) -> bool { return instanceOf<Lantern>(e); }),
			 new Rectangle(x, y, 8, 8, Rectangle::CENTER_DIMS))) {
		int xx = (e->x >> 4) - x;
		int yy = (e->y >> 4) - y;
		int rr = e->getLightRadius() - 1;
		if (xx * xx + yy * yy < rr * rr) {
			return true;
		}
	}

	return false;
}

void Level::generateSpawnerStructures() {
	if (depth != -4) {
		for (int i = 0; i < divide(18, -depth) * (w / 128); i++) {
			/// For generating spawner dungeons
			MobAi* m = nullptr;
			int r = random->nextInt(5);

			if (r == 1) {
				m = new Skeleton(-depth);
			} else if (r == 2 || r == 0) {
				m = new Slime(-depth);
			} else {
				m = new Zombie(-depth);
			}

			Spawner* sp = new Spawner(m);
			int x3 = random->nextInt(16 * w) / 16;
			int y3 = random->nextInt(16 * h) / 16;
			if (getTile(x3, y3) == Tiles::get(u"dirt"_s)) {
				bool xaxis2 = random->nextBoolean();

				if (xaxis2) {
					for (int s2 = x3; s2 < w - s2; s2++) {
						if (getTile(s2, y3) == Tiles::get(u"rock"_s)) {
							sp->x = (s2 << 4) - 24;
							sp->y = (y3 << 4) - 24;
						}
					}
				} else {
					for (int s2 = y3; s2 < h - s2; s2++) {
						if (getTile(x3, s2) == Tiles::get(u"rock"_s)) {
							sp->x = x3 * 16 - 24;
							sp->y = s2 * 16 - 24;
						}
					}
				}

				if (sp->x == 0 && sp->y == 0) {
					sp->x = x3 * 16 - 8;
					sp->y = y3 * 16 - 8;
				}

				if (getTile(sp->x >> 4, sp->y >> 4) == Tiles::get(u"rock"_s)) {
					setTile(sp->x >> 4, sp->y >> 4, Tiles::get(u"dirt"_s));
				}

				Structure::mobDungeonCenter->draw(this, sp->x >> 4, sp->y >> 4);

				if (getTile(sp->x >> 4, (sp->y >> 4) - 4) == Tiles::get(u"dirt"_s)) {
					Structure::mobDungeonNorth->draw(this, sp->x >> 4, (sp->y >> 4) - 5);
				}
				if (getTile(sp->x >> 4, (sp->y >> 4) + 4) == Tiles::get(u"dirt"_s)) {
					Structure::mobDungeonSouth->draw(this, sp->x >> 4, (sp->y >> 4) + 5);
				}
				if (getTile((sp->x >> 4) + 4, sp->y >> 4) == Tiles::get(u"dirt"_s)) {
					Structure::mobDungeonEast->draw(this, (sp->x >> 4) + 5, sp->y >> 4);
				}
				if (getTile((sp->x >> 4) - 4, sp->y >> 4) == Tiles::get(u"dirt"_s)) {
					Structure::mobDungeonWest->draw(this, (sp->x >> 4) - 5, sp->y >> 4);
				}

				add(sp);
				for (int rpt = 0; rpt < 2; rpt++) {
					if (random->nextInt(2) != 0) {
						continue;
					}
					Chest* c = new Chest();
					int chance = -depth;

					c->populateInvRandom(random, u"minidungeon"_s, chance);

					add(c, sp->x - 16 + rpt * 32, sp->y - 16);
				}
			}
		}
	} else {
		for (int i = 0; i < 18 * (w / 128); i++) {
			/// For generating spawner dungeons
			MobAi* m = nullptr;
			int r = random->nextInt(2);

			if (r == 1) {
				m = new Knight(2);
			} else {
				m = new Snake(2);
			}

			Spawner* sp = new Spawner(m);
			int x3 = random->nextInt(16 * w) / 16;
			int y3 = random->nextInt(16 * h) / 16;
			if (getTile(x3, y3) == Tiles::get(u"Obsidian"_s)) {
				bool xaxis2 = random->nextBoolean();

				if (xaxis2) {
					for (int s2 = x3; s2 < w - s2; s2++) {
						if (getTile(s2, y3) == Tiles::get(u"Obsidian Wall"_s)) {
							sp->x = s2 * 16 - 24;
							sp->y = y3 * 16 - 24;
						}
					}
				} else {
					for (int s2 = y3; s2 < h - s2; s2++) {
						if (getTile(x3, s2) == Tiles::get(u"Obsidian Wall"_s)) {
							sp->x = x3 * 16 - 24;
							sp->y = s2 * 16 - 24;
						}
					}
				}

				if (sp->x == 0 && sp->y == 0) {
					sp->x = x3 * 16 - 8;
					sp->y = y3 * 16 - 8;
				}

				if (getTile(sp->x >> 4, sp->y >> 4) == Tiles::get(u"Obsidian Wall"_s)) {
					setTile(sp->x >> 4, sp->y >> 4, Tiles::get(u"dirt"_s));
				}

				Structure::dungeonSpawner->draw(this, sp->x >> 4, sp->y >> 4);

				add(sp);
				for (int rpt = 0; rpt < 2; rpt++) {
					if (random->nextInt(2) != 0) {
						continue;
					}
					DungeonChest* c = new DungeonChest(random);
					chestCount++;

					add(c, sp->x - 16 + rpt * 32, sp->y - 16);
				}
			}
		}
	}
}

void Level::generateVillages() {
	int lastVillageX = 0;
	int lastVillageY = 0;

	for (int i = 0; i < w / 128 * 2; i++) {
		// Makes 2-8 villages based on world size

		for (int t = 0; t < 10; t++) {
			// Tries 10 times for each one

			int x = random->nextInt(w);
			int y = random->nextInt(h);

			// Makes sure the village isn't to close to the previous village
			if (getTile(x, y) == Tiles::get(u"grass"_s) && (Math::abs(x - lastVillageX) > 16 && Math::abs(y - lastVillageY) > 16)) {
				lastVillageX = x;
				lastVillageY = y;

				// A number between 2 and 4
				int numHouses = random->nextInt(3) + 2;

				// Loops for each house in the village
				for (int hs = 0; hs < numHouses; hs++) {
					bool hasChest = random->nextBoolean();
					bool twoDoors = random->nextBoolean();
					int overlay = random->nextInt(2) + 1;

					// Basically just gets what offset this house should have from the center of the village
					int xo = hs == 0 || hs == 3 ? -4 : 4;
					int yo = hs < 2 ? -4 : 4;

					xo += random->nextInt(5) - 2;
					yo += random->nextInt(5) - 2;

					if (twoDoors) {
						Structure::villageHouseTwoDoor->draw(this, x + xo, y + yo);
					} else {
						Structure::villageHouseNormal->draw(this, x + xo, y + yo);
					}

					// Make the village look ruined
					if (overlay == 1) {
						Structure::villageRuinedOverlay1->draw(this, x + xo, y + yo);
					} else { // overlay == 2
						Structure::villageRuinedOverlay2->draw(this, x + xo, y + yo);
					}

					// Add a chest to some of the houses
					if (hasChest) {
						Chest* c = new Chest();
						c->populateInvRandom(random, u"villagehouse"_s, 1);
						add(c, (x + random->nextInt(2) + xo) << 4, (y + random->nextInt(2) + yo) << 4);
					}
				}

				break;
			}
		}
	}
}

void Level::generateDungeonStructures() {
	for (int i = 0; i < Math::sqrt(w); i++) {
		int x = random->nextInt(w - 2) + 1;
		int y = random->nextInt(h - 2) + 1;

		if (x > 8 && y > 8) {
			if (x < w - 8 && y < w - 8) {
				if (random->nextInt(2) == 1) {
					Structure::dungeonGarden->draw(this, x, y);
				} else {
					Structure::dungeonChest->draw(this, x, y, lambda<Consumer<Furniture*>>([=, this](Furniture* furniture) {
						if (instanceOf<DungeonChest>(furniture)) {
							cast<DungeonChest>(furniture)->populateInv(random);
						}
					}));
				}
			}
		}
	}
}

void Level::regenerateBossRoom() {
	if (depth == -4) {
		Structure::dungeonBossRoom->draw(chunkManager, w / 2, h / 2); // Generating the boss room at the center.
		for (int x = w / 2 - 4; x < w / 2 + 5; x++) {                 // Resetting tile data.
			for (int y = h / 2 - 4; y < h / 2 + 5; y++) {
				setData(x, y, 0);
			}
		}
	}
}

String Level::toString() {
	return u"Level(depth="_s + depth + u")"_s;
}

Level::CustomToIntFunction::CustomToIntFunction() {}

int Level::CustomToIntFunction::applyAsInt(Entity* e) {
	return e->y;
}

} // namespace minicraft
