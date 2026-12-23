#pragma once

#include "minicraft/level/ChunkManager.h"

namespace minicraft {

/** Generates chunks on its own threads. All the methods are for the thread of the game. */
class ChunkGenerator {
public:
	/** Asks for a chunk, unless it was already asked for. */
	static void request(ChunkManager* map, int x, int y, int level, int64_t seed);

	/** Generates the chunks near this one first, and forgets the requests that are far from it. */
	static void setFocus(int x, int y);

	/** Puts the chunks that are ready in their levels. */
	static void publish();

	/** Waits for all the requested chunks and publishes them. */
	static void waitUntilIdle();
};

} // namespace minicraft
