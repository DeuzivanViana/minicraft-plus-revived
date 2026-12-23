#pragma once

#include "minicraft/entity/ClientTickable.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Mob;
class Screen;

class Arrow : public Entity, public ClientTickable {
	Direction* dir = nullptr;
	int damage = 0;

public:
	Mob* owner = nullptr;

private:
	int speed = 0;
	SpriteLinker::LinkedSprite* sprite = nullptr;

public:
	Arrow(Mob* owner, Direction* dir, int dmg);
	Arrow(Mob* owner, int x, int y, Direction* dir, int dmg);

	/**
	 * Generates information about the arrow.
	 * @return string representation of owner, xdir, ydir and damage.
	 */
	String getData();
	void tick() override;
	bool isSolid() override;
	void render(Screen* screen) override;
};

} // namespace minicraft
