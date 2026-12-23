#pragma once

#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Player;
class PotionType;
class Tile;

class PotionItem : public StackableItem {
public:
	static ArrayList<Item*>* getAllInstances();
	PotionType* type = nullptr;

private:
	explicit PotionItem(PotionType* type);
	PotionItem(PotionType* type, int count);

public:
	// The return value is used to determine if the potion was used, which means being discarded.
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;

protected:
	bool interactOn(bool subClassSuccess, Player* player);

public:
	/// Only ever called to load from file
	static bool applyPotion(Player* player, PotionType* type, int time);

	/// Main apply potion method
	static bool applyPotion(Player* player, PotionType* type, bool addEffect);
	bool equals(Item* other) override;
	int hashCode() override;
	bool interactsWithWorld() override;
	PotionItem* copy() override;
	using StackableItem::interactOn;
};

} // namespace minicraft
