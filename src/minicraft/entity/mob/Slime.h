#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Screen;

class Slime : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;
	int jumpTime = 0; // jumpTimer, also acts as a rest timer before the next jump

public:
	/**
	 * Creates a slime of the given level.
	 * @param lvl Slime's level.
	 */
	explicit Slime(int lvl);
	void tick() override;
	void randomizeWalkDir(bool byChance) override;
	bool move(int xd, int yd) override;
	void render(Screen* screen) override;
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
