#pragma once

#include "minicraft/level/ChunkManager.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class Player;
class SaveBatch;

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
	/** The files of the world that is saved, or null when the files are written at once. */
	SaveBatch* batch = nullptr;
	void writeJSON(String filename, String json);

private:
	/**
	 * This is the main save method. Called by all Save() methods.
	 * @param worldFolder The folder of where to save
	 */
	explicit Save(File* worldFolder);

public:
	/**
	 * This will save world options
	 * The files are written in the background, see `SaveWriter`.
	 * @param worldname The name of the world.
	 * @param notify Whether to tell the player when it is done.
	 */
	explicit Save(String worldname, bool notify = true);

	/**
	 * This will save the settings in the settings menu.
	 */
	Save();
	Save(Player* player, bool writePlayer);
	void writeToFile(String filename, List<String>* savedata);
	/** Joins the values of a file of a world. */
	static String join(String filename, List<String>* values);
	static void writeJSONToFile(String filename, String json);

private:
	void writeGame(String filename);
	void writePrefs();
	void writeUnlocks();
	void writeWorld(String filename);
	void writeChunk(String folder, ChunkManager::Chunk* chunk);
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
