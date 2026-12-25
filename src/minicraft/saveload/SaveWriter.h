#pragma once

#include "minicraft/level/ChunkManager.h"
#include "runtime/Runtime.h"

namespace minicraft {

/**
 * The files of one save of a world. They are written next to the old ones first, and then replace them in the order in which they were
 * added, so that a stopped save leaves a world that can be loaded.
 */
class SaveBatch : public Object {
public:
	const String world;
	const bool notify;
	ArrayList<String>* paths;
	ArrayList<Supplier<String>*>* contents;
	/** The chunks that the batch saves. */
	ArrayList<ChunkManager::Chunk*>* chunks;
	bool failed = false;
	int unsavedTicks = 0; // Those that it saves

	/** With `notify`, the player is told when the world is saved. A failure is always told. */
	SaveBatch(String world, bool notify);
	/** Adds a file. Its content is asked for on another thread, so it may not depend on anything that changes. */
	void add(String path, Supplier<String>* content);
	void add(String path, String content);
	/** Writes all the files. */
	void write();
};

/** Writes the worlds on its own thread. */
class SaveWriter {
public:
	static void submit(SaveBatch* batch);
	/** Waits until all the files are on the disk. Any thread can call it. */
	static void waitUntilIdle();
	/** Waits like `waitUntilIdle`, and returns whether everything since the last `poll` was saved. */
	static bool waitUntilSaved();
	/** Tells the player how the saves ended. Only for the thread of the game. */
	static void poll();
};

} // namespace minicraft
