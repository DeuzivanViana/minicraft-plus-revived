#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Tile;

class Tiles final : public Object {
public:
	/// Idea: to save tile names while saving space, I could encode the names in base 64 in the save file...^M
	/// Then, maybe, I would just replace the id numbers with id names, make them all private, and then make a get(String) method, parameter is tile name.
	static ArrayList<String>* oldids;

private:
	static HashMap<Short, Tile*>* tiles;
	/** The tiles by name and by id, for a fast search. They are filled when all the tiles exist, and only read after that. */
	static HashMap<String, Tile*>* tilesByName;
	static Array<Tile*> tilesById;
	static void index();

public:
	// Standard tile explosion blacklist
	// Tiles (as IDs) included cannot be damaged by explosions such as by TNTs and creepers.
	static Set<Short>* explosionBlacklist;
	static void initTileList();
	/** Adds a tile of a mod with the next free id. The id is only valid until the game is closed, so nothing may save it. */
	static void add(Tile* tile);
	/** Forgets the tiles that were added. No world may be open and no chunk may be in the making. */
	static void removeMods();
	static bool contains(String name);

	static Tile* get(String name);
	static Tile* get(int16_t id);
	static String getName(String descriptName);
	static HashMap<Short, Tile*>* getAll();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
