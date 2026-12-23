#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class MobAi;
class Player;

class Spawner : public Furniture {
	Random* rnd = nullptr;
	static constexpr int ACTIVE_RADIUS = 8 << 4;
	static constexpr int minSpawnInterval = 200;
	static constexpr int maxSpawnInterval = 500;
	static constexpr int minMobSpawnChance = 10; // 1 in minMobSpawnChance chance of calling trySpawn every interval.

public:
	MobAi* mob = nullptr;

private:
	int health = 0;
	int lvl = 0;
	int maxMobLevel = 0;
	int spawnTick = 0;

	/**
	 * Initializes the spawners variables to the corresponding values from the mob.
	 * @param m The mob which this spawner will spawn.
	 */
	void initMob(MobAi* m);

public:
	/**
	 * Creates a new spawner for the mob m.
	 * @param m Mob which will be spawned.
	 */
	explicit Spawner(MobAi* m);

private:
	/**
	 * Returns the classname of a class.
	 * @param c The class.
	 * @return String representation of the classname.
	 */
	static String getClassName(Class* c);

public:
	void tick() override;

private:
	/**
	 * Resets the spawner so it can spawn another mob.
	 */
	void resetSpawnInterval();

	/**
	 * Tries to spawn a new mob.
	 */
	void trySpawn();

public:
	bool interact(Player* player, Item* item, Direction* attackDir) override;
	bool use(Player* player) override;
	Furniture* copy() override;
};

} // namespace minicraft
