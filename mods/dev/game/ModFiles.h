#pragma once

#include <string>

namespace dev {

/** Loads the mods of the player again, when a button is pressed or one of their files changes. */
class ModFiles {
public:
	static inline bool watching = false;

	/** Loads them before the next tick in which that is possible. */
	static void reload() { request(""); }
	/** Loads only the mod in this folder again, if it adds nothing to worlds. */
	static void reload(const std::string& folder) { request(folder); }
	/** Whether the last try failed, because the world could not be saved. */
	static bool hasFailed() { return failed; }
	static void beforeTick();

private:
	static inline bool requested = false, failed = false;
	static inline std::string requestedFolder; // Empty: all
	static void request(const std::string& folder);
};

} // namespace dev
