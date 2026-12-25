#pragma once

#include "runtime/Json.h"
#include "runtime/Runtime.h"

namespace minicraft {

class SaveBatch;

/**
 * What a world remembers about its players besides the game itself: the chat, who may use the commands of operators, and who muted whom.
 * It is in `mods.json` in the folder of the world. Worlds without this file open as always, and it is only written when there is something to keep.
 */
class WorldNotes {
	static JSONObject* describe();

public:
	static constexpr int MAX_MESSAGES = 50, MAX_PLAYERS = 100, MAX_SIZE = 4 << 20;

	/** Forgets those of the world before, and reads those of a folder unless it is null. */
	static void open(String folder);
	/** Keeps what belongs to the current player, a guest that leaves or whose world is saved. */
	static void keep(String id);
	/** Gives the current player what was kept. */
	static void restore(String id);
	static void write(String folder, SaveBatch* batch);
};

} // namespace minicraft
