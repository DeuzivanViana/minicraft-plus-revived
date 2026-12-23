#pragma once

#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class Tile;

class BucketItem : public StackableItem {
public:
	class Fill;

	class Fill : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Empty,
			ORD_Water,
			ORD_Lava,
		};

		static Fill* Empty;
		static Fill* Water;
		static Fill* Lava;

		static Array<Fill*> values();
		static Fill* valueOf(String name);

		Tile* contained = nullptr;
		int offset = 0;
		Fill(String enumName, int enumOrdinal, Tile* contained, int offset);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	static ArrayList<Item*>* getAllInstances();

private:
	static BucketItem::Fill* getFilling(Tile* tile);
	BucketItem::Fill* filling = nullptr;
	explicit BucketItem(BucketItem::Fill* fill);
	BucketItem(BucketItem::Fill* fill, int count);

public:
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;

private:
	/**
	 * This method exists due to the fact that buckets are stackable, but only one should be changed at one time.
	 */
	BucketItem* editBucket(Player* player, BucketItem::Fill* newFill);

public:
	bool equals(Item* other) override;
	int hashCode() override;
	BucketItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
