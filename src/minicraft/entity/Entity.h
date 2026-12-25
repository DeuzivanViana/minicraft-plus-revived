#pragma once

#include "minicraft/entity/Tickable.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class Direction;
class Item;
class Level;
class Player;
class Rectangle;
class Screen;

class Entity : public Object, public Tickable {
protected:
	/* I guess I should explain something real quick. The coordinates between tiles and entities are different.
	 * The world coordinates for tiles is 128x128
	 * The world coordinates for entities is 2048x2048
	 * This is because each tile is 16x16 pixels big
	 * 128 x 16 = 2048.
	 * When ever you see a ">>", it means that it is a right shift operator. This means it shifts bits to the right (making them smaller)
	 * x >> 4 is the equivalent to x / (2^4). Which means it's dividing the X value by 16. (2x2x2x2 = 16)
	 * xt << 4 is the equivalent to xt * (2^4). Which means it's multiplying the X tile value by 16.
	 *
	 * These bit shift operators are used to easily get the X & Y coordinates of a tile that the entity is standing on.
	 */

	// Entity coordinates are per pixel, not per tile; each tile is 16x16 entity pixels.
	Random* random = nullptr;

public:
	int x = 0; // x, y entity coordinates on the map
	int y = 0; // x, y entity coordinates on the map

protected:
	int pushTime = 0;
	int multiPushTime = 0;        // Time for each push; multi is for multiplayer, to make it so not so many updates are sent.
	Direction* pushDir = nullptr; // The direction to push the furniture

private:
	int xr = 0;           // x, y radius of entity
	int yr = 0;           // x, y radius of entity
	bool removed = false; // If the entity is to be removed from the level.

protected:
	Level* level = nullptr; // The level that the entity is on.

public:
	int col = 0; // Current color.

	// Numeric unique identifier for the entity.
	int eid = 0;

	/**
	 * Default constructor for the Entity class.
	 * Assings null/none values to the instace variables.
	 * The exception is removed which is set to true, and
	 * lastUpdate which is set to System.nanoTime().
	 * @param xr X radius of entity.
	 * @param yr Y radius of entity.
	 */
	Entity(int xr, int yr);

protected:
	/** Changes the size of the body, which is twice the radius. */
	void setRadius(int xr, int yr) {
		this->xr = xr;
		this->yr = yr;
	}

public:
	virtual void render(Screen* screen) = 0;
	void tick() override = 0;

	/**
	 * Returns true if the entity is removed from the level, otherwise false.
	 * @return removed
	 */
	bool isRemoved();

	/**
	 * Returns the level which this entity belongs in.
	 * @return level
	 */
	Level* getLevel();

	/**
	 * Returns a Rectangle instance using the defined bounds of the entity.
	 */
	Rectangle* getBounds();

	/**
	 * Returns true if this entity is found in the rectangle specified by given two coordinates.
	 */
	bool isTouching(Rectangle* area);

	/**
	 * Returns if this entity stops other solid entities from moving.
	 */
	virtual bool isSolid();

	/**
	 * Determines if the given entity should prevent this entity from moving.
	 */
	virtual bool blocks(Entity* e);
	virtual bool canSwim();

	/**
	 * Tries to let the player push this entity.
	 *
	 * @param player The player doing the pushing.
	 */
	virtual void tryPush(Player* player);

protected:
	virtual int getPushTimeDelay();

public:
	virtual bool canWool();
	bool canBurn();
	bool canBeAffectedByLava();
	int burningDuration = 0;
	virtual int getLightRadius();

protected:
	/**
	 * If this entity is touched by another entity (extended by sub-classes)
	 */
	virtual void touchedBy(Entity* entity);

public:
	/**
	 * Interacts with the entity this method is called on
	 * @param player The player attacking
	 * @param item The item the player attacked with
	 * @param attackDir The direction to interact
	 * @return If the interaction was successful
	 */
	virtual bool interact(Player* player, Item* item, Direction* attackDir);

	/**
	 * Moves an entity horizontally and vertically. Returns whether entity was unimpeded in it's movement.
	 */
	virtual bool move(int xd, int yd);

protected:
	/**
	 * Moves the entity a long only on X axis without "teleporting".
	 * Will throw exception otherwise.<br>
	 * Note that this should only be invoked by `#move(int, int)`.
	 * @param d Displacement relative to the axis; should be non-zero
	 * @return true if the move was successful, false if not.
	 */
	bool moveX(int d);

	/**
	 * Moves the entity a long only on X axis without "teleporting".
	 * Will throw exception otherwise.<br>
	 * Note that this should only be invoked by `#move(int, int)`.
	 * @param d Displacement relative to the axis; should be non-zero
	 * @return true if there is movement, false if not.
	 */
	bool moveY(int d);

	/**
	 * Moves the entity by checking entity hit boxes being interacted with the given possible length of straight path.
	 * @param sgn One-dimensional direction of displacement
	 * @param hitBoxFront The front boundary of hit box
	 * @param maxFront Maximum position can be reached with front hit box (firstly checked by tile hot box)
	 * @param xMove The value of the willing x movement
	 * @param yMove The value of the willing y movement
	 * @param incrementMove The movement call when the movement is possible
	 * @param hitBoxLeft The left boundary of hit box
	 * @param hitBoxRight The right boundary of hit box
	 * @param bumpingHandler The consumer handling bumping into a new tile;
	 * 	the first parameter takes the front tile position and second one takes the horizontal position
	 * @param steppingHandler The consumer handling stepping on a new tile;
	 * 	the first parameter takes the front tile position and second one takes the horizontal position
	 * @return `true` if the movement is successful, `false` otherwise.
	 * @see Level#calculateMaxFrontClosestTile(int, int, int, int, int, BiPredicate)
	 */
	bool moveByEntityHitBoxChecks(int sgn, int hitBoxFront, int maxFront, IntSupplier* xMove, IntSupplier* yMove, Action* incrementMove,
		int hitBoxLeft, int hitBoxRight, BiConsumer<Integer, Integer>* bumpingHandler, BiConsumer<Integer, Integer>* steppingHandler);

public:
	/**
	 * Checks if the entity is able to naturally be despawned in general conditions. Handles (despawns) if true.
	 */
	virtual void handleDespawn();

	/**
	 * This exists as a way to signify that the entity has been removed through player action and/or world action; basically, it's actually gone, not just removed from a level because it's out of range or something. Calls to this method are used to, say, drop items.
	 */
	virtual void die();

	/**
	 * Removes the entity from the level.
	 */
	virtual void remove();

	/**
	 * This should ONLY be called by the Level class. To properly remove an entity from a level, use level.remove(entity)
	 */
	void remove(Level* level);

	/**
	 * This should ONLY be called by the Level class. To properly add an entity to a level, use level.add(entity)
	 */
	void setLevel(Level* level, int x, int y);
	bool isWithin(int tileRadius, Entity* other);

protected:
	/**
	 * Returns the closest player to this entity.
	 * @return the closest player.
	 */
	Player* getClosestPlayer();

	/**
	 * Returns the closes player to this entity.
	 * If this is called on a player it can return itself.
	 * @param returnSelf determines if the method can return itself.
	 * @return The closest player to this entity.
	 */
	Player* getClosestPlayer(bool returnSelf);

public:
	String toString() override;

protected:
	virtual List<String>* getDataPrints();

public:
	bool equals(Object* other) override;
	int hashCode() override;
};

} // namespace minicraft
