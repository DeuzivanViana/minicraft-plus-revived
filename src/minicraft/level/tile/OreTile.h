#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Item;
class Level;
class Mob;
class Player;
class Screen;
class SpriteAnimation;

/// this is all the spikey stuff (except "cloud cactus")
class OreTile : public Tile {
public:
	class OreType;

private:
	OreTile::OreType* type = nullptr;

public:
	class OreType : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Iron,
			ORD_Lapis,
			ORD_Gold,
			ORD_Gem,
			ORD_Cloud,
		};

		static OreType* Iron;
		static OreType* Lapis;
		static OreType* Gold;
		static OreType* Gem;
		static OreType* Cloud;

		static Array<OreType*> values();
		static OreType* valueOf(String name);

		Item* drop = nullptr;
		SpriteAnimation* sheet = nullptr;
		OreType(String enumName, int enumOrdinal, Item* drop, SpriteAnimation* sheet);
		Item* getOre();

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	explicit OreTile(OreTile::OreType* o);
	void render(Screen* screen, Level* level, int x, int y) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	Item* getOre();
	void hurt(Level* level, int x, int y, int dmg) override;
	void bumpedInto(Level* level, int x, int y, Entity* entity) override;
};

} // namespace minicraft
