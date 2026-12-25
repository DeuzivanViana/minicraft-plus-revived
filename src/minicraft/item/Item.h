#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Level;
class Mob;
class Player;
class Screen;
class Tile;

class Item : public Object {
	/* Note: Most of the stuff in the class is expanded upon in StackableItem/PowerGloveItem/FurnitureItem/etc */
	String name;

public:
	SpriteLinker::LinkedSprite* sprite = nullptr;
	bool used_pending =
		false; // This is for multiplayer, when an item has been used, and is pending server response as to the outcome, this is set to true so it cannot be used again unless the server responds that the item wasn't used. Which should basically replace the item anyway, soo... yeah. this never gets set back.
	explicit Item(String name);
	Item(String name, SpriteLinker::LinkedSprite* sprite);

	/**
	 * Renders an item on the HUD
	 */
	void renderHUD(Screen* screen, int x, int y, int fontColor);

	/**
	 * Determines what happens when the player interacts with a tile
	 */
	virtual bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir);

	/**
	 * Returning true causes this item to be removed from the player's active item slot
	 */
	virtual bool isDepleted();

	/**
	 * Returns if the item can attack mobs or not
	 */
	virtual bool canAttack();

	/**
	 * Sees if an item equals another item
	 */
	virtual bool equals(Item* item);
	int hashCode() override;

	/**
	 * This returns a copy of this item, in all necessary detail.
	 */
	virtual Item* copy() = 0;
	String toString() override;

	/**
	 * Gets the necessary data to send over a connection. This data should always be directly input-able into Items.get() to create a valid item with the given properties.
	 */
	virtual String getData();

	/**
	 * Gets the description used for display item information.
	 */
	String getDescription();
	String getName();

	// Returns the String that should be used to display this item in a menu or list.
	virtual String getDisplayName();
	virtual bool interactsWithWorld();

	/** Called when a player attacks or works with this item in the hand. Items of mods can do something here. */
	virtual void onSwing(Player* player) {}
	/** Called after a player hurt a creature with this item. */
	virtual void onHit(Player* player, Mob* target, int damage) {}
};

} // namespace minicraft
