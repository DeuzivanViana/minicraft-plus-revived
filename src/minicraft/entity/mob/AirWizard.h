#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Screen;

class AirWizard : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;

public:
	static bool beaten;
	static bool active;
	static AirWizard* entity;

private:
	int attackDelay = 0;
	int attackTime = 0;
	int attackType = 0;

public:
	/**
	 * This is used by the spawner to spawn air wizards. `lvl` is unused.
	 */
	explicit AirWizard(int lvl);

	/**
	 * Constructor for the AirWizard.
	 */
	AirWizard();
	void tick() override;
	void doHurt(int damage, Direction* attackDir) override;
	void render(Screen* screen) override;
	void touchedBy(Entity* entity) override;

	/**
	 * What happens when the air wizard dies
	 */
	void die() override;
	int getMaxLevel() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
