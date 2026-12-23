#pragma once

#include "minicraft/entity/ClientTickable.h"
#include "minicraft/entity/Entity.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Item;
class Screen;

class ItemEntity : public Entity, public ClientTickable {
	int lifeTime = 0; // The life time of this entity in the level
	double xa = 0;    // The x, y, and z accelerations.
	double ya = 0;    // The x, y, and z accelerations.
	double za = 0;    // The x, y, and z accelerations.
	double xx = 0;    // The x, y, and z coordinates; in double precision.
	double yy = 0;    // The x, y, and z coordinates; in double precision.
	double zz = 0;    // The x, y, and z coordinates; in double precision.

public:
	Item* item = nullptr; // The item that this entity is based off of.

private:
	int time = 0; // Time it has lasted in the level

	// Solely for multiplayer use.
	bool pickedUp = false;
	int64_t pickupTimestamp = 0;

public:
	/**
	 * Creates an item entity of the item item at position (x,y) with size 2*2.
	 * @param item Item to add as item entity
	 * @param x position on map
	 * @param y position on map
	 */
	ItemEntity(Item* item, int x, int y);

	/**
	 * Creates an item entity of the item item at position (x,y) with size 2*2.
	 * @param item Item to add as item entity.
	 * @param x position on map
	 * @param y position on map
	 * @param zz z position?
	 * @param lifetime lifetime (in ticks) of the entity.
	 * @param time starting time (in ticks) of the entity.
	 * @param xa x velocity
	 * @param ya y velocity
	 * @param za z velocity?
	 */
	ItemEntity(Item* item, int x, int y, double zz, int lifetime, int time, double xa, double ya, double za);

	/**
	 * Returns a string representation of the itementity
	 * @return string representation of this entity
	 */
	String getData();
	void tick() override;
	bool isSolid() override;
	void render(Screen* screen) override;
	void touchedBy(Entity* entity) override;
	List<String>* getDataPrints() override;
};

} // namespace minicraft
