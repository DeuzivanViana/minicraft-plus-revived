#pragma once

#include "minicraft/level/ChunkManager.h"

namespace minicraft {

/** Generates chunks on its own threads. All the methods are for the thread of the game. */
class ChunkGenerator {
public:
	/** Asks for a chunk, unless it was already asked for. */
	static void request(ChunkManager* map, int x, int y, int level, int64_t seed);

	static constexpr int MAX_PLAYERS = 4;

	/**
	 * Generates the chunks near the players first, and forgets the requests that are far from all of them.
	 * @param place 0 for the player of this device, or the place of a guest
	 */
	static void setFocus(int x, int y, int place = 0);
	/** Forgets a guest that left. */
	static void removeFocus(int place);

	/** Puts the chunks that are ready in their levels. */
	static void publish();

	/** Waits for all the requested chunks and publishes them. */
	static void waitUntilIdle();
};

} // namespace minicraft
