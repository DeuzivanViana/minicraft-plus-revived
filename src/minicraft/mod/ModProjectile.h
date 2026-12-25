#pragma once

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

class Mob;

/** Something of a mod that flies. If a player shot it, it hits creatures, and otherwise players. It is not saved, like the arrows of the game. */
class ModProjectile : public Entity {
public:
	class Kind : public Object {
	public:
		String name;
		int damage = 1, lifetime = 120;
		bool throughWalls = false;
		SpriteLinker::LinkedSprite* sprite = nullptr;

		static String getSpriteKey(String name) { return u"projectile/"_s + name.toLowerCase(); }
	};

	static constexpr double MAX_SPEED = 16;

private:
	Kind* kind;
	Mob* owner;
	double exactX, exactY, speedX, speedY;
	int age = 0;

	/** Hits whoever is here. Returns whether that ends the flight. */
	bool hit();

public:
	/** The speeds are in pixels for each tick. */
	ModProjectile(Kind* kind, Mob* owner, double speedX, double speedY);

	Kind* getKind() { return kind; }
	void tick() override;
	void render(Screen* screen) override;
	bool isSolid() override { return false; }
};

} // namespace minicraft
