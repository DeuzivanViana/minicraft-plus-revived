#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ContentMod;

/** The mods in the folder `mods` of the game, each in a folder or an archive of its own. */
class ContentMods {
public:
	static constexpr int MAX_MODS = 100;

	static File* getFolder();
	/** Loads the mods that are on. Called once, after the content of the game itself exists and before a world is open. */
	static void loadAll();
	/** All mods that were found, also those that are off or have an error. */
	static ArrayList<ContentMod*>* getAll();
	/** Gives the textures of the mods to the game again, after the resource packs replaced all textures. */
	static void applyTextures();

	/** Turns a mod on or off for the next start of the game. */
	static void setEnabled(ContentMod* mod, bool enabled);
	/**
	 * Keeps an archive in the folder of mods, for the next start of the game. It replaces an older version that was imported.
	 * Throws an `IOException` if this is not a mod.
	 */
	static ContentMod* importArchive(Array<uint8_t> archive);
	/** Deletes the archive of a mod. Mods in folders belong to the player, who deletes them. */
	static void remove(ContentMod* mod);
	/** Whether something changed that only counts after the game starts again. */
	static bool needsRestart();
};

} // namespace minicraft
