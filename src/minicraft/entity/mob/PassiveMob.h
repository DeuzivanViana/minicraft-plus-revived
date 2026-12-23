#pragma once

#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Level;
class Screen;

class PassiveMob : public MobAi {
protected:
	int color = 0;

public:
	/**
	 * Constructor for a non-hostile (passive) mob.
	 * healthFactor = 3.
	 * @param sprites The mob's sprites.
	 */
	explicit PassiveMob(Array<Array<SpriteLinker::LinkedSprite*>> sprites);

	/**
	 * Constructor for a non-hostile (passive) mob.
	 * @param sprites The mob's sprites.
	 * @param healthFactor Determines the mobs health. Will be multiplied by the difficulty
	 * 	and then added with 5.
	 */
	PassiveMob(Array<Array<SpriteLinker::LinkedSprite*>> sprites, int healthFactor);
	void handleDespawn() override;
	void render(Screen* screen) override;
	void randomizeWalkDir(bool byChance) override;
	void die() override;

	/**
	 * Checks a given position in a given level to see if the mob can spawn there.
	 * Passive mobs can only spawn on grass or flower tiles.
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
