#pragma once

#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModProjectile.h"
#include "minicraft/mod/ModSource.h"
#include "minicraft/mod/chat/Chat.h"

namespace minicraft {

class Item;
class JsonReader;
class MinicraftImage;
class Recipe;
class Tile;
class TouchArrangement;

/** A mod that a player installed: content that is described in JSON, and scripts for what it does. See docs/modding.md for the format. */
class ContentMod : public Object {
	ModSource* source = nullptr;
	HashMap<String, MinicraftImage*>* itemTextures = nullptr;
	HashMap<String, MinicraftImage*>* tileTextures = nullptr;
	HashMap<String, MinicraftImage*>* entityTextures = nullptr; // By the keys of the sprites
	HashMap<String, String>* titles = nullptr;
	HashMap<String, String>* itemNames = nullptr; // From upper case to how they are written
	HashMap<String, String>* tileNames = nullptr;
	HashMap<String, String>* creatureNames = nullptr;
	HashMap<String, String>* projectileNames = nullptr;
	ArrayList<Item*>* items = nullptr;
	ArrayList<Tile*>* tiles = nullptr;
	HashMap<String, ArrayList<Recipe*>*>* recipes = nullptr;
	HashMap<String, ModCreature::Kind*>* creatures = nullptr; // By the full name
	HashMap<String, ModProjectile::Kind*>* projectiles = nullptr;
	ModScripts* scripts = nullptr; // Null if there are none
	bool loaded = false;
	JSONObject* menus = nullptr;
	TouchArrangement* touch = nullptr;
	MinicraftImage* icon = nullptr;
	int api = 1;                   // The version that the mod was made for

	JSONArray* readList(String file, int maxEntries);
	String readName(JsonReader* entry, HashMap<String, String>* names);
	MinicraftImage* readTexture(String folder, String fullName, int width, int height);
	String findTile(String name);
	void readItem(JsonReader* entry, String fullName);
	void readTile(JsonReader* entry, String fullName);
	void readRecipe(JsonReader* entry);
	void readCreature(JsonReader* entry, String fullName);
	void readProjectile(JsonReader* entry, String fullName);
	Array<ModTile::Drop> readDrops(JsonReader* entry);
	/** Runs the script that an entry names. Returns null if it names none. */
	String readScript(JsonReader* entry);

public:
	/** The version of the format of mods, which each mod names. */
	static constexpr int API_VERSION = 4;
	static constexpr int MAX_JSON_SIZE = 1 << 20, MAX_TEXTURE_SIZE = 1 << 18;
	static constexpr int MAX_KEYS = 16;
	static constexpr int MAX_ITEMS = 2000, MAX_TILES = 1000, MAX_RECIPES = 5000, MAX_CREATURES = 500, MAX_PROJECTILES = 500;

	File* file = nullptr; // Null while it is imported
	String id, name, version, description = u""_s, author = u""_s;
	String error = u""_s; // Why it is not in the game. Empty if nothing is wrong
	bool enabled = true;
	bool wasEnabled = true; // When the mods were loaded
	/** A key that a mod gives to its players. */
	class Key : public Object {
	public:
		String name;   // For the script
		String action; // For `InputHandler`
		String key;    // At first
		String title;
	};
	ArrayList<ChatCommand*>* commands = new ArrayList<ChatCommand*>();
	ArrayList<Key*>* keys = new ArrayList<Key*>();
	String interfaceScript = nullptr; // The script with the screens of the mod, or null

	/** Reads only `mod.json`. If it is wrong, the mod has an error and its id is the name of the file. */
	explicit ContentMod(File* file);
	/** Reads `mod.json` of an archive in the memory. Throws an `IOException` if it is wrong. */
	explicit ContentMod(platform::ByteStream* archive);

	/** Reads and checks everything and adds it to the game. If something is wrong, nothing is added and the mod has an error. */
	void load();
	/** Whether the content of the mod is in the game. */
	bool isLoaded() { return loaded; }
	ModScripts* getScripts() { return scripts; }
	/** Whether it adds things to worlds, or only changes how the game looks. */
	bool hasWorldContent();
	/** The arrangement of the menus of the game that the mod wants, or null. */
	JSONObject* getMenus() { return menus; }
	/** The arrangement of the touch buttons that the mod wants, or null. */
	TouchArrangement* getTouchArrangement() { return touch; }
	/** The picture for the list of mods, 16 x 16, or null. */
	MinicraftImage* getIcon() { return icon; }
	/** Takes the scripts out of the game. Only for mods without content for worlds. */
	void unload();
	/** Takes the recipes out of the game again. The other content is removed by the lists that it is in. */
	void removeRecipes();
	/** Finds an item of this mod or of the game. Throws an `IOException` if there is none, like the next two. */
	String findItem(String name);
	ModCreature::Kind* findCreature(String name);
	ModProjectile::Kind* findProjectile(String name);

	/** Gives the textures to the game again, after all textures were removed. */
	void applyTextures();

private:
	void createLists();
	void readInformation();
	void readContent();
};

} // namespace minicraft
