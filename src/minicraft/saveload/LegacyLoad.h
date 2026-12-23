#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class DeathChest;
class Entity;
class Game;
class Inventory;
class Item;
class Player;
class Version;

/// This class is simply a way to seperate all the old, compatibility complications into a seperate file.
class LegacyLoad : public Object {
public:
	String location;

private:
	static String extension;

public:
	ArrayList<String>* data = nullptr;
	ArrayList<String>* extradata = nullptr;
	bool hasloadedbigworldalready = false;
	Version* currentVer = nullptr;
	Version* worldVer = nullptr;
	bool oldSave = false;
	Game* game = nullptr;

private:
	DeathChest* deathChest = nullptr;

public:
	explicit LegacyLoad(String worldname);
	explicit LegacyLoad(File* unlocksFile);
	void loadFromFile(String filename);

protected:
	void updateUnlocks(File* file);

private:
	int playerac = 0; // This is a temp storage var for use to restore player arrow count.

public:
	void loadGame(String filename);
	void loadWorld(String filename);
	void loadPlayer(String filename, Player* player);
	void loadInventory(String filename, Inventory* inventory);
	void loadItemToInventory(String item, Inventory* inventory);

private:
	void loadItem(Inventory* inventory, Item* item);
	String subOldName(String oldName);

public:
	void loadEntities(String filename, Player* player);
	Entity* getEntity(String string, Player* player, int mobLevel);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
