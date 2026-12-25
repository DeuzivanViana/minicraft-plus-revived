#pragma once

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
class ToolType;

class Tile : public Object {
public:
	class Material;

	static int tickCount; // A global tickCount used in the Lava & water tiles.

protected:
	Random* random = nullptr;

public:
	/**
	 * This is used by wall tiles to get what material they're made of.
	 */
	class Material : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Wood,
			ORD_Stone,
			ORD_Obsidian,
			ORD_LavaStone,
		};

		static Material* Wood;
		static Material* Stone;
		static Material* Obsidian;
		static Material* LavaStone;

		static Array<Material*> values();
		static Material* valueOf(String name);

		static Array<Tile::Material*> values_;

	private:
		ToolType* requiredTool = nullptr;

	public:
		Material(String enumName, int enumOrdinal, ToolType* requiredTool);
		ToolType* getRequiredTool();

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	String name;
	int16_t id = 0;
	int light = 1;

protected:
	bool maySpawn_ = false;
	SpriteAnimation* sprite = nullptr;

public:
	Tile(String name, SpriteAnimation* sprite);
	/** The tile is not in the game anymore, so its sprite does not have to follow the resource packs. */
	void removeSprite();

	/**
	 * This method is used by tiles to specify the default "data" they have in a level's data array.
	 * Used for starting health, color/type of tile, etc.
	 */
	// At least, that was the idea at first...
	int getDefaultData();

	/**
	 * Render method, used in sub-classes
	 */
	virtual void render(Screen* screen, Level* level, int x, int y);
	virtual bool maySpawn();
	virtual void onTileSet(Level* level, int x, int y);

	/**
	 * Returns if the player can walk on it, overrides in sub-classes
	 */
	virtual bool mayPass(Level* level, int x, int y, Entity* e);

	/**
	 * Gets the light radius of a tile, Bigger number = bigger circle
	 */
	virtual int getLightRadius(Level* level, int x, int y);

	/**
	 * Hurt the tile with a specified amount of damage.
	 * @param level The level this happened on.
	 * @param x X pos of the tile.
	 * @param y Y pos of the tile.
	 * @param source The mob that damaged the tile.
	 * @param dmg Damage to taken.
	 * @param attackDir The direction of the player hitting.
	 * @return If the damage was applied.
	 */
	virtual bool hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir);

	/**
	 * Hurt the tile with a specified amount of damage.
	 * @param level The level this happened on.
	 * @param x X position of the tile.
	 * @param y Y position of the tile.
	 * @param dmg The damage taken.
	 */
	virtual void hurt(Level* level, int x, int y, int dmg);

	/**
	 * What happens when you run into the tile (ex: run into a cactus)
	 */
	virtual void bumpedInto(Level* level, int xt, int yt, Entity* entity);

	/**
	 * Update method
	 */
	virtual bool tick(Level* level, int xt, int yt);

	/**
	 * What happens when you are inside the tile (ex: lava)
	 */
	virtual void steppedOn(Level* level, int xt, int yt, Entity* entity);

	/**
	 * Called when you hit an item on a tile (ex: Pickaxe on rock).
	 * @param level The level the player is on.
	 * @param xt X position of the player in tile coordinates (32x per tile).
	 * @param yt Y position of the player in tile coordinates (32px per tile).
	 * @param player The player who called this method.
	 * @param item The item the player is currently holding.
	 * @param attackDir The direction of the player attacking.
	 * @return Was the operation successful?
	 */
	virtual bool interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir);

	/**
	 * Executed when the tile is exploded.
	 * The call for this method is done just before the tiles are changed to exploded tiles.
	 * @param level The level we are on.
	 * @param xt X position of the tile.
	 * @param yt Y position of the tile.
	 * @return true if successful.
	 */
	bool onExplode(Level* level, int xt, int yt);

	/** Whether the tile connects to grass tile in appearance. */
	virtual bool connectsToGrass(Level* level, int x, int y);

	/** Whether the tile connects to sand tile in appearance. */
	virtual bool connectsToSand(Level* level, int x, int y);

	/** Whether the tile connects to fluid tile in appearance. */
	virtual bool connectsToFluid(Level* level, int x, int y);

	/**
	 * @deprecated This should be planned to be removed as this method is not ideally used.
	 * 	The current only usage is in `Level#setTile(int, int, String)`.
	 */
	int getData(String data);

	/**
	 * @deprecated Similar to `#getData(String)`. Also, param `thisData` is unused.
	 * 	The current only usage is in `minicraft.item.TileItem#interactOn(Tile, Level, int, int, Player, Direction)`.
	 */
	bool matches(int thisData, String tileInfo);
	virtual String getName(int data);
	static String getData(int depth, int x, int y);
	bool equals(Object* other) override;
	int hashCode() override;
};

} // namespace minicraft
