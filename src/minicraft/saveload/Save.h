#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Player;

class Save : public Object {
public:
	String location;
	File* folder = nullptr;

private:
	// Used to indent the .json files
	static constexpr int indent = 4;

public:
	static String extension;
	List<String>* data = nullptr;

private:
	/**
	 * This is the main save method. Called by all Save() methods.
	 * @param worldFolder The folder of where to save
	 */
	explicit Save(File* worldFolder);

public:
	/**
	 * This will save world options
	 * @param worldname The name of the world.
	 */
	explicit Save(String worldname);

	/**
	 * This will save the settings in the settings menu.
	 */
	Save();
	Save(Player* player, bool writePlayer);
	static void writeFile(String filename, Array<String> lines);
	void writeToFile(String filename, List<String>* savedata);
	static void writeToFile(String filename, Array<String> savedata, bool isWorldSave);
	static void writeJSONToFile(String filename, String json);

private:
	void writeGame(String filename);
	void writePrefs();
	void writeUnlocks();
	void writeWorld(String filename);
	void writePlayer(String filename, Player* player);

public:
	static void writePlayer(Player* player, List<String>* data);

private:
	void writeInventory(String filename, Player* player);

public:
	static void writeInventory(Player* player, List<String>* data);

private:
	void writeEntities(String filename);

public:
	static String writeEntity(Entity* e, bool isLocalSave);
};

} // namespace minicraft
