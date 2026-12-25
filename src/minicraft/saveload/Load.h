#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;
class DeathChest;
class Entity;
class Inventory;
class Item;
class Player;
class Version;

class Load : public Object {
	String location;
	static String extension;
	float percentInc = 0;
	ArrayList<String>* data = nullptr;
	ArrayList<String>* extradata = nullptr; // These two are changed when loading a new file. (see loadFromFile())
	Version* worldVer = nullptr;
	DeathChest* deathChest = nullptr;
	bool isGuest = false;

public:
	explicit Load(String worldname);
	Load(String worldname, bool loadGame);
	Load();
	explicit Load(Version* worldVersion);
	Load(bool loadConfig, bool partialLoad);
	Version* getWorldVersion();
	static ArrayList<String>* loadFile(String filename);

private:
	void loadFromFile(String filename);
	void loadFromFile(String filename, List<String>* data);

	/**
	 * Source: Note: This method is copied from MiniMods.
	 */
	static ArrayList<String>* splitUnwrappedCommas(String input);

public:
	static String loadFromFile(String filename, bool isWorldSave);

private:
	void loadGame(String filename);
	void loadMode(String modedata);
	void loadPrefsOld(String filename, bool partialLoad);
	void loadPrefs(String filename, bool partialLoad);
	void loadUnlocksOld(String filename);
	void loadUnlocks(String filename);
	void loadWorld(String filename);
	void loadWorldInf(String filename);
	static Pattern* OLD_TORCH_TILE_REGEX;

public:
	static void loadTile(Version* worldVer, ChunkManager* map, int x, int y, String tileName, String tileData);
	void loadPlayer(String filename, Player* player);
	void loadPlayer(Player* player, List<String>* origData);
	/**
	 * Loads what `Host` saved of a guest, and puts the player into the level.
	 * @param playerData The version of the game, and then the same as for `loadPlayer`
	 */
	static void loadGuest(Player* player, List<String>* playerData, List<String>* inventoryData);
	/** Reads the values of a small file of a world, or returns null if there is none. */
	static ArrayList<String>* readWorldFile(String path);
	static String subOldName(String name, Version* worldVer);
	void loadInventory(String filename, Inventory* inventory);
	void loadInventory(Inventory* inventory, List<String>* data);

private:
	void loadItem(Inventory* inventory, Item* item);
	void loadEntities(String filename);

public:
	static Entity* loadEntity(String entityData, Version* worldVer, bool isLocalSave);

private:
	static Entity* getEntity(String string, int mobLevel);

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
