#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/DyeItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Level;
class Player;

class Bed : public Furniture {
	static HashMap<DyeItem::DyeColor*, SpriteLinker::LinkedSprite*>* sprites;
	static HashMap<DyeItem::DyeColor*, SpriteLinker::LinkedSprite*>* itemSprites;

public:
	Furniture* copy() override;

private:
	static HashMap<Player*, Bed*>* sleepingPlayers;
	static HashMap<Player*, Level*>* sleepingLevels; // Where they return to

public:
	DyeItem::DyeColor* color = nullptr;

	/**
	 * Creates a new furniture with the name Bed and the bed sprite and color.
	 */
	Bed();
	explicit Bed(DyeItem::DyeColor* color);

	/**
	 * Called when the player attempts to get in bed.
	 */
	bool use(Player* player) override;
	static bool checkCanSleep(Player* player);
	static bool sleeping();
	static bool inBed(Player* player);
	static Level* getBedLevel(Player* player);

	// Get the player "out of bed"; used on the client only.
	static void removePlayer(Player* player);
	static void removePlayers();

	// Client should not call this.
	static void restorePlayer(Player* player);

	// Client should not call this.
	static void restorePlayers();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
