#pragma once

#include "minicraft/level/tile/Tile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Item;
class Level;
class Mob;
class Player;
class Screen;
class SpriteAnimation;

class FlowerTile : public Tile {
public:
	class FlowerVariant;

	class FlowerVariant : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_OXEYE_DAISY,
			ORD_ROSE,
			ORD_SUNFLOWER,
			ORD_ALLIUM,
			ORD_BLUE_ORCHID,
			ORD_CORNFLOWER,
			ORD_DANDELION,
			ORD_HYDRANGEA,
			ORD_IRIS,
			ORD_ORANGE_TULIP,
			ORD_PINK_TULIP,
			ORD_RED_TULIP,
			ORD_WHITE_TULIP,
			ORD_PEONY,
			ORD_PERIWINKLE,
			ORD_PINK_LILY,
			ORD_WHITE_LILY,
			ORD_POPPY,
			ORD_VIOLET,
		};

		static FlowerVariant* OXEYE_DAISY;
		static FlowerVariant* ROSE;
		static FlowerVariant* SUNFLOWER;
		static FlowerVariant* ALLIUM;
		static FlowerVariant* BLUE_ORCHID;
		static FlowerVariant* CORNFLOWER;
		static FlowerVariant* DANDELION;
		static FlowerVariant* HYDRANGEA;
		static FlowerVariant* IRIS;
		static FlowerVariant* ORANGE_TULIP;
		static FlowerVariant* PINK_TULIP;
		static FlowerVariant* RED_TULIP;
		static FlowerVariant* WHITE_TULIP;
		static FlowerVariant* PEONY;
		static FlowerVariant* PERIWINKLE;
		static FlowerVariant* PINK_LILY;
		static FlowerVariant* WHITE_LILY;
		static FlowerVariant* POPPY;
		static FlowerVariant* VIOLET;

		static Array<FlowerVariant*> values();
		static FlowerVariant* valueOf(String name);

		String name_;
		SpriteAnimation* sprite = nullptr;
		FlowerVariant(String enumName, int enumOrdinal, String name, SpriteAnimation* sprite);
		String getName();

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	explicit FlowerTile(String name);
	bool connectsToGrass(Level* level, int x, int y) override;
	bool tick(Level* level, int xt, int yt) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool interact(Level* level, int x, int y, Player* player, Item* item, Direction* attackDir) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	using Tile::hurt;
};

} // namespace minicraft
