#pragma once

#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Screen;

class MobAi : public Mob {
public:
	int randomWalkTime = 0;
	int randomWalkChance = 0;
	int randomWalkDuration = 0;
	int xmov = 0;
	int ymov = 0;

private:
	int lifetime = 0;

protected:
	int age = 0; // Not private because it is used in Sheep.java.

private:
	bool slowtick = false;

public:
	/**
	 * Constructor for a mob with an ai.
	 * @param sprites All of this mob's sprites.
	 * @param maxHealth Maximum health of the mob.
	 * @param lifetime How many ticks this mob can live before its removed.
	 * @param rwTime How long the mob will walk in a random direction. (random walk duration)
	 * @param rwChance The chance of this mob will walk in a random direction (random walk chance)
	 */
	MobAi(Array<Array<SpriteLinker::LinkedSprite*>> sprites, int maxHealth, int lifetime, int rwTime, int rwChance);
	void handleDespawn() override;

protected:
	/**
	 * Checking whether the mob is within any light. From tiles or from lanterns.
	 * @return `true` if the mob is within any light.
	 */
	bool isWithinLight();

	/**
	 * Checks if the mob should sleep this tick.
	 * @return true if mob should sleep, false if not.
	 */
	bool skipTick();

public:
	void tick() override;
	void render(Screen* screen) override;
	bool move(int xd, int yd) override;
	void doHurt(int damage, Direction* attackDir) override;
	bool canWool() override;

	/**
	 * Sets the mob to walk in a random direction for a given amount of time.
	 * @param byChance true if the mob should always get a new direction to walk, false if
	 * 	there should be a chance that the mob moves.
	 */
	virtual void randomizeWalkDir(bool byChance);

protected:
	/**
	 * Adds some items to the level.
	 * @param mincount Least amount of items to add.
	 * @param maxcount Most amount of items to add.
	 * @param items Which items should be added.
	 */
	void dropItem(int mincount, int maxcount, Array<Item*> items);

	/**
	 * Determines if a friendly mob can spawn here.
	 * @param level The level the mob is trying to spawn in.
	 * @param x X map coordinate of spawn.
	 * @param y Y map coordinate of spawn.
	 * @param playerDist Max distance from the player the mob can be spawned in.
	 * @param soloRadius How far out can there not already be any entities.
	 * 	This is multiplied by the monster density of the level
	 * @return true if the mob can spawn, false if not.
	 */
	static bool checkStartPos(Level* level, int x, int y, int playerDist, int soloRadius);

public:
	/**
	 * Returns the maximum level of this mob.
	 * @return max level of the mob.
	 */
	virtual int getMaxLevel() = 0;

protected:
	void die(int points);
	void die(int points, int multAdd);

public:
	using Entity::die;
};

} // namespace minicraft
