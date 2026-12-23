#pragma once

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Player;
class Screen;

/**
 * Many furniture classes are very similar; they might not even need to be there at all...
 */
class Furniture : public Entity {
public:
	SpriteLinker::LinkedSprite* sprite = nullptr;
	SpriteLinker::LinkedSprite* itemSprite = nullptr;
	String name;

	/**
	 * Constructor for the furniture entity.
	 * Size will be set to 3.
	 * @param name Name of the furniture.
	 * @param sprite Furniture sprite.
	 */
	Furniture(String name, SpriteLinker::LinkedSprite* sprite, SpriteLinker::LinkedSprite* itemSprite);

	/**
	 * Constructor for the furniture entity.
	 * Radius is only used for collision detection.
	 * @param name Name of the furniture.
	 * @param sprite Furniture sprite.
	 * @param xr Horizontal radius.
	 * @param yr Vertical radius.
	 */
	Furniture(String name, SpriteLinker::LinkedSprite* sprite, SpriteLinker::LinkedSprite* itemSprite, int xr, int yr);
	virtual Furniture* copy();
	void tick() override;

	/**
	 * Draws the furniture on the screen.
	 */
	void render(Screen* screen) override;

	/**
	 * Called when the player presses the MENU key in front of this.
	 */
	virtual bool use(Player* player);
	bool blocks(Entity* e) override;
	void touchedBy(Entity* entity) override;

	/**
	 * Used in PowerGloveItem.java to let the user pick up furniture.
	 * @param player The player picking up the furniture.
	 */
	bool interact(Player* player, Item* item, Direction* attackDir) override;
	bool canWool() override;
};

} // namespace minicraft
