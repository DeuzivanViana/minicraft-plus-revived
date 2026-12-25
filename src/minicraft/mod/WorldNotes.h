#pragma once

#include "runtime/Json.h"
#include "runtime/Runtime.h"

namespace minicraft {

class SaveBatch;

/**
 * What a world remembers about its players besides the game itself: the chat, who may use the commands of operators, who muted whom, and what the
 * scripts of mods remember.
 * It is in `mods.json` in the folder of the world. Worlds without this file open as always, and it is only written when there is something to keep.
 */
class WorldNotes {
	static JSONObject* describe();

public:
	static constexpr int MAX_MESSAGES = 50, MAX_PLAYERS = 100, MAX_SIZE = 4 << 20, MAX_VALUES = 64, MAX_VALUES_SIZE = 4096;

	/** Forgets those of the world before, and reads those of a folder unless it is null. */
	static void open(String folder);
	/** Keeps what belongs to the current player, a guest that leaves or whose world is saved. */
	static void keep(String id);
	/** Gives the current player what was kept. */
	static void restore(String id);
	/** A number, text or boolean that a mod remembers about the world, or null. */
	static Object* getValue(String mod, String key);
	/** Forgets it if the value is null. Throws an `IllegalArgumentException` above the limits. */
	static void setValue(String mod, String key, Object* value);
	static void write(String folder, SaveBatch* batch);
};

} // namespace minicraft
