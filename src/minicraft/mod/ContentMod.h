#pragma once

#include "minicraft/mod/ModSource.h"

namespace minicraft {

class Item;
class JsonReader;
class MinicraftImage;
class Recipe;
class Tile;

/** A mod that a player installed: items, tiles and recipes that are described in JSON. See docs/modding.md for the format. */
class ContentMod : public Object {
	ModSource* source = nullptr;
	HashMap<String, MinicraftImage*>* itemTextures = nullptr;
	HashMap<String, MinicraftImage*>* tileTextures = nullptr;
	HashMap<String, String>* titles = nullptr;
	HashMap<String, String>* itemNames = nullptr; // From upper case to how they are written
	HashMap<String, String>* tileNames = nullptr;
	ArrayList<Item*>* items = nullptr;
	ArrayList<Tile*>* tiles = nullptr;
	HashMap<String, ArrayList<Recipe*>*>* recipes = nullptr;

	JSONArray* readList(String file, int maxEntries);
	String readName(JsonReader* entry, HashMap<String, String>* names);
	void readTexture(String folder, String fullName, int size, HashMap<String, MinicraftImage*>* textures);
	/** Finds an item of this mod or of the game. Throws if there is none. */
	String findItem(String name);
	String findTile(String name);
	void readItem(JsonReader* entry, String fullName);
	void readTile(JsonReader* entry, String fullName);
	void readRecipe(JsonReader* entry);

public:
	/** The version of the format of mods, which each mod names. */
	static constexpr int API_VERSION = 1;
	static constexpr int MAX_JSON_SIZE = 1 << 20, MAX_TEXTURE_SIZE = 1 << 18;
	static constexpr int MAX_ITEMS = 2000, MAX_TILES = 1000, MAX_RECIPES = 5000;

	File* file = nullptr; // Null while it is imported
	String id, name, version, description = u""_s;
	String error = u""_s; // Why it is not in the game. Empty if nothing is wrong
	bool enabled = true;

	/** Reads only `mod.json`. If it is wrong, the mod has an error and its id is the name of the file. */
	explicit ContentMod(File* file);
	/** Reads `mod.json` of an archive in the memory. Throws an `IOException` if it is wrong. */
	explicit ContentMod(platform::ByteStream* archive);

	/** Reads and checks everything and adds it to the game. If something is wrong, nothing is added and the mod has an error. */
	void load();
	/** Gives the textures to the game again, after all textures were removed. */
	void applyTextures();

private:
	void createLists();
	void readInformation();
	void readContent();
};

} // namespace minicraft
