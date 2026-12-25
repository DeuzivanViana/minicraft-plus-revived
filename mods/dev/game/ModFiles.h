#pragma once

namespace dev {

/** Loads the mods of the player again, when a button is pressed or one of their files changes. */
class ModFiles {
public:
	static inline bool watching = false;

	/** Loads them before the next tick in which that is possible. */
	static void reload() { requested = true; }
	/** Whether the last try failed, because the world could not be saved. */
	static bool hasFailed() { return failed; }
	static void beforeTick();

private:
	static inline bool requested = false, failed = false;
};

} // namespace dev
