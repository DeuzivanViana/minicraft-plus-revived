#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Knight : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;

public:
	/**
	 * Creates a knight of a given level.
	 * @param lvl The knights level.
	 */
	explicit Knight(int lvl);
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
