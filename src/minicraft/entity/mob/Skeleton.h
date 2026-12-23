#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Skeleton : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;
	int arrowtime = 0;
	int artime = 0;

public:
	/**
	 * Creates a skeleton of a given level.
	 * @param lvl The skeleton's level.
	 */
	explicit Skeleton(int lvl);
	void tick() override;
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
