#pragma once

#include "minicraft/entity/mob/PassiveMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Cow : public PassiveMob {
	static Array<Array<SpriteLinker::LinkedSprite*>> sprites;

public:
	/**
	 * Creates the cow with the right sprites and color.
	 */
	Cow();
	void die() override;
	void tick() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
