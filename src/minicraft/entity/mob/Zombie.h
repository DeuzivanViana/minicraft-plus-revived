#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Zombie : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;

public:
	/**
	 * Creates a zombie of the given level.
	 * @param lvl Zombie's level.
	 */
	explicit Zombie(int lvl);
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
