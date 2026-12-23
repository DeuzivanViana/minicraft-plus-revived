#pragma once

#include "minicraft/gfx/SpriteLinker.h"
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

class TreeTile : public Tile {
public:
	class TreeType;

private:
	static SpriteLinker::LinkedSprite* oakSprite;
	static SpriteLinker::LinkedSprite* oakSpriteFull;
	static SpriteLinker::LinkedSprite* spruceSprite;
	static SpriteLinker::LinkedSprite* spruceSpriteFull;
	static SpriteLinker::LinkedSprite* birchSprite;
	static SpriteLinker::LinkedSprite* birchSpriteFull;
	static SpriteLinker::LinkedSprite* ashSprite;
	static SpriteLinker::LinkedSprite* ashSpriteFull;
	static SpriteLinker::LinkedSprite* aspenSprite;
	static SpriteLinker::LinkedSprite* aspenSpriteFull;
	static SpriteLinker::LinkedSprite* firSprite;
	static SpriteLinker::LinkedSprite* firSpriteFull;
	static SpriteLinker::LinkedSprite* willowSprite;
	static SpriteLinker::LinkedSprite* willowSpriteFull;

public:
	class TreeType : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_OAK,
			ORD_SPRUCE,
			ORD_BIRCH,
			ORD_ASH,
			ORD_ASPEN,
			ORD_FIR,
			ORD_WILLOW,
		};

		static TreeType* OAK;
		static TreeType* SPRUCE;
		static TreeType* BIRCH;
		static TreeType* ASH;
		static TreeType* ASPEN;
		static TreeType* FIR;
		static TreeType* WILLOW;

		static Array<TreeType*> values();
		static TreeType* valueOf(String name);

		SpriteLinker::LinkedSprite* treeSprite = nullptr;
		SpriteLinker::LinkedSprite* treeSpriteFull = nullptr;
		TreeType(String enumName, int enumOrdinal, SpriteLinker::LinkedSprite* treeSprite, SpriteLinker::LinkedSprite* treeSpriteFull);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	explicit TreeTile(String name);
	bool connectsToGrass(Level* level, int x, int y) override;
	void render(Screen* screen, Level* level, int x, int y) override;
	bool tick(Level* level, int xt, int yt) override;
	bool mayPass(Level* level, int x, int y, Entity* e) override;
	bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) override;
	bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) override;
	void hurt(Level* level, int x, int y, int dmg) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
