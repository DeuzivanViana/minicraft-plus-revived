#pragma once

#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModEvent.h"
#include "minicraft/mod/ModLand.h"
#include "minicraft/mod/ModOption.h"
#include "minicraft/mod/ModProjectile.h"
#include "minicraft/mod/ModSource.h"
#include "minicraft/mod/chat/Chat.h"

namespace minicraft {

class Item;
class JsonReader;
class MinicraftImage;
class ModRules;
class Recipe;
class Sound;
class Tile;
class TouchArrangement;

/** A mod that a player installed: content that is described in JSON, and scripts for what it does. See docs/modding.md for the format. */
class ContentMod : public Object {
	ModSource* source = nullptr;
	HashMap<String, MinicraftImage*>* itemTextures = nullptr;
	HashMap<String, MinicraftImage*>* tileTextures = nullptr;
	HashMap<String, MinicraftImage*>* entityTextures = nullptr; // By the keys of the sprites
	HashMap<String, Sound*>* sounds = nullptr; // By their keys
	HashMap<String, String>* titles = nullptr;
	HashMap<String, String>* texts = nullptr; // Translations, by the English text
	HashMap<String, String>* itemNames = nullptr; // From upper case to how they are written
	HashMap<String, String>* tileNames = nullptr;
	HashMap<String, String>* creatureNames = nullptr;
	HashMap<String, String>* projectileNames = nullptr;
	HashMap<String, String>* biomeNames = nullptr;
	HashMap<String, String>* eventNames = nullptr;
	ArrayList<Item*>* items = nullptr;
	ArrayList<Tile*>* tiles = nullptr;
	HashMap<String, ArrayList<Recipe*>*>* recipes = nullptr;
	HashMap<String, ModCreature::Kind*>* creatures = nullptr; // By the full name
	HashMap<String, ModProjectile::Kind*>* projectiles = nullptr;
	ArrayList<ModLand::Feature*>* features = nullptr;
	ArrayList<ModLand::Structure*>* structures = nullptr;
	HashMap<String, ModLand::GroundBiome*>* biomes = nullptr;
	ArrayList<ModEvent::Kind*>* events = nullptr;
	ModRules* rules = nullptr; // Null if it changes none
	ModScripts* scripts = nullptr; // Null if there are none
	bool loaded = false;
	JSONObject* menus = nullptr;
	TouchArrangement* touch = nullptr;
	MinicraftImage* icon = nullptr;
	int api = 1;                   // The version that the mod was made for

	JSONArray* readList(String file, int maxEntries);
	String readName(JsonReader* entry, HashMap<String, String>* names);
	MinicraftImage* readTexture(String folder, String fullName, int width, int height);
	/** The mod with this content, which is this one or one that it needs, or null. `names` are its names of this kind. */
	ContentMod* findOwner(String name, HashMap<String, String>* ContentMod::*names, String* found);
	String find(String name, HashMap<String, String>* ContentMod::*names, bool known, String kind);
	void readSounds();
	void readTexts();
	void setNames();
	void readItem(JsonReader* entry, String fullName);
	void readTile(JsonReader* entry, String fullName);
	void readRecipe(JsonReader* entry);
	void readCreature(JsonReader* entry, String fullName);
	void readProjectile(JsonReader* entry, String fullName);
	/** What the mod adds to new land. */
	void readLand();
	/** Rules and events */
	void readWorld();
	/** Runs the script that an entry names. Returns null if it names none. */
	String readScript(JsonReader* entry);

public:
	/** The version of the format of mods, which each mod names. */
	static constexpr int API_VERSION = 4;
	static constexpr int MAX_JSON_SIZE = 1 << 20, MAX_TEXTURE_SIZE = 1 << 18;
	static constexpr int MAX_KEYS = 16, MAX_NEEDS = 20;
	static constexpr int MAX_SOUND_SIZE = 1 << 20, MAX_SOUNDS = 100, MAX_SOUNDS_SIZE = 16 << 20;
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
	/** Another mod whose content this one uses. */
	class Need : public Object {
	public:
		String id, version; // The version can be empty.
		ContentMod* mod = nullptr; // While both are loaded
	};
	ArrayList<Need*>* needs = new ArrayList<Need*>();
	ArrayList<ModOption*>* options = new ArrayList<ModOption*>();
	ArrayList<ChatCommand*>* commands = new ArrayList<ChatCommand*>();
	ArrayList<Key*>* keys = new ArrayList<Key*>();
	String worldScript = nullptr; // The script that hears what happens in the world, or null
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
	/** Finds an item of this mod or of the game. Throws an `IOException` if there is none, like the next ones. */
	String findItem(String name);
	/**
	 * The item of this name for a script, which can also use the full names of mods that this one does not need. Null if such a mod is not
	 * there or has no such item. Throws an `IOException` for other unknown names, because those are mistakes.
	 */
	Item* findItemOfAnyMod(String name);
	String findTile(String name);
	/** A biome of the surface. */
	String findBiome(String name);
	ModCreature::Kind* findCreature(String name);
	/** All kinds of creatures that this mod adds. */
	ArrayList<ModCreature::Kind*>* getCreatures();
	ModProjectile::Kind* findProjectile(String name);
	ModEvent::Kind* findEvent(String name);
	/** A list of items, how many of each, in the field of an entry. */
	Array<ModTile::Drop> readDrops(JsonReader* entry, String field = u"drops"_s);

	/** Gives the textures and sounds to the game again, after all of them were removed. */
	void applyResources();

	/** The key of a sound of this mod, or the name itself if it has no such sound. */
	String getSoundKey(String name);
	/** The file of a sound, for guests who do not have the mod. */
	Array<uint8_t> readSound(String key);
	/** A text of the mod in the language of the player, or the same text if there is no translation. */
	String translate(String text);
	/** The language was changed. */
	void updateLanguage();
	/** Whether the version is the wanted one or a newer one. */
	bool isAtLeast(String wanted);

private:
	void createLists();
	void readInformation();
	void readContent();
};

} // namespace minicraft
