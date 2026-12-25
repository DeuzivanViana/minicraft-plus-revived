#pragma once

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Tile;
class Tnt;

class Mob : public Entity {
protected:
	Mob* attacker = nullptr; // Who hurts this mob, during `doHurt`
	Array<Array<SpriteLinker::LinkedSprite*>>
		sprites; // This contains all the mob's sprites, sorted first by direction (index corresponding to the dir variable), and then by walk animation state.

public:
	int walkDist =
		0; // How far we've walked currently, incremented after each movement. This is used to change the sprite; "(walkDist >> 3) & 1" switches between a value of 0 and 1 every 8 increments of walkDist.
	Direction* dir = nullptr; // The direction the mob is facing, used in attacking and rendering. 0 is down, 1 is up, 2 is left, 3 is right
	int hurtTime = 0;         // A delay after being hurt, that temporarily prevents further damage for a short time

private:
	int xKnockback =
		0; // The amount of vertical/horizontal knockback that needs to be inflicted, if it's not 0, it will be moved one pixel at a time.
	int yKnockback =
		0; // The amount of vertical/horizontal knockback that needs to be inflicted, if it's not 0, it will be moved one pixel at a time.

public:
	int health = 0;
	int maxHealth = 0; // The amount of health we currently have, and the maximum.
	int walkTime = 0;
	int speed = 0;
	int tickTime = 0; // Incremented whenever tick() is called, is effectively the age in ticks
	int noActionTime = 0;

	/**
	 * Default constructor for a mob.
	 * Default x radius is 4, and y radius is 3.
	 * @param sprites All of this mob's sprites.
	 * @param health The mob's max health.
	 */
	Mob(Array<Array<SpriteLinker::LinkedSprite*>> sprites, int health);

	/**
	 * Updates the mob.
	 */
	void tick() override;
	bool move(int xd, int yd) override;

private:
	bool move(int xd, int yd, bool changeDir);

protected:
	/**
	 * The mob immediately despawns if the distance of the closest player is greater than the return value of this.
	 */
	int getDespawnDistance();

	/**
	 * The mob randomly despawns if the distance of the closest player is greater than the return value of this.
	 */
	int getNoDespawnDistance();

	/**
	 * @see #handleDespawn()
	 */
	bool removeWhenFarAway(double distance);

public:
	/**
	 * This is an easy way to make a list of sprites that are all part of the same "Sprite", so they have similar parameters, but they're just at different locations on the spreadsheet.
	 */
	static Array<SpriteLinker::LinkedSprite*> compileSpriteList(
		int sheetX, int sheetY, int width, int height, int mirror, int number, String key);
	static Array<Array<SpriteLinker::LinkedSprite*>> compileMobSpriteAnimations(int sheetX, int sheetY, String key, int size = 2);

private:
	bool isWooling();

public:
	/**
	 * Checks if this Mob is currently on a light tile; if so, the mob sprite is brightened.
	 * @return true if the mob is on a light tile, false if not.
	 */
	bool isLight();

	/**
	 * Checks if the mob is swimming (standing on a liquid tile).
	 * @return true if the mob is swimming, false if not.
	 */
	bool isSwimming();

	/**
	 * Do damage to the mob this method is called on.
	 * @param tile The tile that hurt the player
	 * @param x The x position of the mob
	 * @param y The x position of the mob
	 * @param damage The amount of damage to hurt the mob with
	 */
	void hurt(Tile* tile, int x, int y, int damage);

	/**
	 * Do damage to the mob this method is called on.
	 * @param mob The mob that hurt this mob
	 * @param damage The amount of damage to hurt the mob with
	 */
	void hurt(Mob* mob, int damage);

	/**
	 * Do damage to the mob this method is called on.
	 * @param mob The mob that hurt this mob
	 * @param damage The amount of damage to hurt the mob with
	 * @param attackDir The direction this mob was attacked from
	 */
	void hurt(Mob* mob, int damage, Direction* attackDir);

	/**
	 * @param sec duration in seconds
	 */
	void burn(int sec);

	/**
	 * Executed when a TNT bomb explodes near this mob.
	 * @param tnt The TNT exploding.
	 * @param dmg The amount of damage the explosion does.
	 */
	virtual void onExploded(Tnt* tnt, int dmg);

protected:
	/**
	 * Hurt the mob, based on only damage and a direction
	 * This is overridden in Player.java
	 * @param damage The amount of damage to hurt the mob with
	 * @param attackDir The direction this mob was attacked from
	 */
	virtual void doHurt(int damage, Direction* attackDir);

public:
	/**
	 * Restores health to this mob.
	 * @param heal How much health is restored.
	 */
	void heal(int heal);

protected:
	static Direction* getAttackDir(Entity* attacker, Entity* hurt);

public:
	/**
	 * This checks how the `attacker` can damage this mob.
	 * @param attacker The attacker entity.
	 * @return The calculated damage.
	 */
	virtual int calculateEntityDamage(Entity* attacker, int damage);
};

} // namespace minicraft
