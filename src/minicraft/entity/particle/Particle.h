#pragma once

#include "minicraft/entity/ClientTickable.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Screen;

class Particle : public Entity, public ClientTickable {
	int time = 0; // lifetime elapsed.
	int lifetime = 0;

protected:
	SpriteLinker::LinkedSprite* sprite = nullptr;

public:
	/**
	 * Creates an particle entity at the given position. The particle has a x and y radius = 1.
	 * @param x X map coordinate
	 * @param y Y map coorindate
	 * @param xr x radius of the particle
	 * @param lifetime How many game ticks the particle lives before its removed
	 * @param sprite The particle's sprite
	 */
	Particle(int x, int y, int xr, int lifetime, SpriteLinker::LinkedSprite* sprite);
	Particle(int x, int y, int lifetime, SpriteLinker::LinkedSprite* sprite);
	void tick() override;
	void render(Screen* screen) override;
	bool isSolid() override;
};

} // namespace minicraft
