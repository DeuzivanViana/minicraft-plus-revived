#pragma once

#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Player;
class Screen;

class DeathChest : public Chest {
public:
	class CustomInventory;

private:
	static SpriteLinker::LinkedSprite* normalSprite;
	static SpriteLinker::LinkedSprite* redSprite;

public:
	int time = 0; // Time passed (used for death chest despawn)

private:
	int redtick = 0;                //This is used to determine the shade of red when the chest is about to expire.
	bool reverse = false;           // What direction the red shade (redtick) is changing.
	Inventory* inventory = nullptr; // Implement the inventory locally instead.

public:
	/**
	 * Creates a custom chest with the name Death Chest
	 */
	DeathChest();
	explicit DeathChest(Player* player);

	// For death chest time count, I imagine.
	void tick() override;
	void render(Screen* screen) override;
	bool use(Player* player) override;
	void take(Player* player);
	void touchedBy(Entity* other) override;
	Inventory* getInventory() override;

	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomInventory : public Inventory {
		DeathChest* outer;

	public:
		CustomInventory(DeathChest* outer);
	};
};

} // namespace minicraft
