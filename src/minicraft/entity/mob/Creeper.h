#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Screen;

class Creeper : public EnemyMob {
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> sprites;
	static constexpr int MAX_FUSE_TIME = 60;
	static constexpr int TRIGGER_RADIUS = 64;
	static constexpr int BLAST_DAMAGE = 50;
	int fuseTime = 0;
	bool fuseLit = false;

public:
	explicit Creeper(int lvl);
	bool move(int xd, int yd) override;
	void tick() override;
	void render(Screen* screen) override;
	void touchedBy(Entity* entity) override;
	bool canWool() override;
	void die() override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
