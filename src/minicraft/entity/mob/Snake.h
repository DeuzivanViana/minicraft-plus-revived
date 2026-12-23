#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;

class Snake : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;

public:
	explicit Snake(int lvl);
	void touchedBy(Entity* entity) override;
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
