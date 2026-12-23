#pragma once

#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Level;
class Screen;

class EnemyMob : public MobAi {
public:
	int lvl = 0;

protected:
	Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites;

public:
	int detectDist = 0;
	void handleDespawn() override;

	/**
	 * Constructor for a hostile (enemy) mob. The level determines what the mob does. sprites contains all the graphics and animations for the mob.
	 * lvlcols is the different color the mob has depending on its level. isFactor determines if the mob's health should be affected by the level and
	 * the difficulty.
	 * @param lvl The mob's level.
	 * @param lvlSprites The mob's sprites (ordered by level, then direction, then animation frame).
	 * @param health How much health the mob has.
	 * @param isFactor false if maxHealth=health, true if maxHealth=health*level*level*difficulty
	 * @param detectDist The distance where the mob will detect the player and start moving towards him/her.
	 * @param lifetime How many ticks this mob will live.
	 * @param rwTime How long the mob will walk in a random direction. (random walk duration)
	 * @param rwChance The chance of this mob will walk in a random direction (random walk chance)
	 */
	EnemyMob(int lvl, Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites, int health, bool isFactor, int detectDist, int lifetime,
		int rwTime, int rwChance);

	/**
	 * Constructor for a hostile (enemy) mob.
	 * Lifetime will be set to 60 * Game.normSpeed.
	 * @param lvl The mob's level.
	 * @param lvlSprites The mob's sprites (ordered by level, then direction, then animation frame).
	 * @param health How much health the mob has.
	 * @param isFactor false if maxHealth=health, true if maxHealth=health*level*level*difficulty
	 * @param detectDist The distance where the mob will detect the player and start moving towards him/her.
	 * @param rwTime How long the mob will walk in a random direction. (random walk duration)
	 * @param rwChance The chance of this mob will walk in a random direction (random walk chance)
	 */
	EnemyMob(int lvl, Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites, int health, bool isFactor, int detectDist, int rwTime,
		int rwChance);

	/**
	 * Constructor for a hostile (enemy) mob.
	 * isFactor=true,
	 * rwTime=60,
	 * rwChance=200.
	 * @param lvl The mob's level.
	 * @param lvlSprites The mob's sprites (ordered by level, then direction, then animation frame).
	 * @param health How much health the mob has.
	 * @param detectDist The distance where the mob will detect the player and start moving towards him/her.
	 */
	EnemyMob(int lvl, Array<Array<Array<SpriteLinker::LinkedSprite*>>> lvlSprites, int health, int detectDist);
	void tick() override;
	void render(Screen* screen) override;
	void touchedBy(Entity* entity) override;
	void die() override;

	/**
	 * Determines if the mob can spawn at the giving position in the given map.
	 * @param level The level which the mob wants to spawn in.
	 * @param x X map spawn coordinate.
	 * @param y Y map spawn coordinate.
	 * @return true if the mob can spawn here, false if not.
	 */
	static bool checkStartPos(Level* level, int x, int y);
	int getMaxLevel() override;
	using MobAi::checkStartPos;
	using MobAi::die;
};

} // namespace minicraft
