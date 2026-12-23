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

public:
	// Standard tile explosion blacklist
	// Tiles (as IDs) included cannot be damaged by explosions such as by TNTs and creepers.
	static Set<Short>* explosionBlacklist;
	static void initTileList();
	static void add(int id, Tile* tile);

private:
	static int overflowCheck;

public:
	static Tile* get(String name);
	static Tile* get(int16_t id);
	static String getName(String descriptName);
	static HashMap<Short, Tile*>* getAll();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
