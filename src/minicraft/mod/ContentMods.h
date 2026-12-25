#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ContentMod;

/** The mods in the folder `mods` of the game, each in a folder or an archive of its own. */
class ContentMods {
public:
	static constexpr int MAX_MODS = 100;

	static File* getFolder();
	/** Loads the mods that are on, when the content of the game itself exists, no other mods are loaded and no world is open. */
	static void loadAll();
	/** Forgets all mods and loads those that are on, as their files are now. No world may be open. */
	static void reloadAll();
	/**
	 * Turns mods on and off without touching the world, if all changes are in mods that add nothing to worlds.
	 * Returns false if that is not possible, and then does nothing.
	 */
	static bool applyInterfaces();
	/** Loads one mod again, as its files are now, if it adds nothing to worlds. Returns false if that is not possible, and then does nothing. */
	static bool reloadInterface(String id);
	/** All mods that were found, also those that are off or have an error. */
	static ArrayList<ContentMod*>* getAll();
	/** Gives the textures and sounds of the mods to the game again, after the resource packs replaced them. */
	static void applyResources();
	/** Has to be called after the player chose another language. */
	static void updateLanguage();
	/** The file of a sound of a mod, or null. */
	static Array<uint8_t> readSound(String key);

	/** Turns a mod on or off, which counts after the next `reloadAll`. */
	static void setEnabled(ContentMod* mod, bool enabled);
	/**
	 * Keeps an archive in the folder of mods. It is loaded by the next `reloadAll`. It replaces an older version that was imported.
	 * Throws an `IOException` if this is not a mod.
	 */
	static ContentMod* importArchive(Array<uint8_t> archive);
	/** Deletes the archive of a mod. Mods in folders belong to the player, who deletes them. */
	static void remove(ContentMod* mod);
	/** Whether something was changed here that only counts after `reloadAll`. */
	static bool hasChanges();
};

} // namespace minicraft
