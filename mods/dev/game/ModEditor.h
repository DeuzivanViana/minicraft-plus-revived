#pragma once

#include "dev/Runtime.h"

namespace dev {

/**
 * Writes the files of mods that are folders. Archives are never changed. Everything that is wrong becomes an `IOException` before anything is
 * written. It does not load the mods again.
 */
class ModEditor {
public:
	static constexpr int MAX_FILE_SIZE = 256 << 10;

	struct ItemForm {
		String name = u""_s, title = u""_s;
		String type = u"material"_s; // Or food, armor, tool
		String tool = u"sword"_s;
		int feed = 3, armor = 50, level = 2, attack = 0;
		int color = 0x3070D0;        // Of the first picture
	};
	struct TileForm {
		String name = u""_s, title = u""_s;
		String tool = u""_s;         // Empty: anything breaks it.
		String behind = u""_s;       // Empty: nothing
		bool solid = true, withItem = true;
		int light = 0, health = 20;
		int color = 0x3070D0;
	};
	struct CreatureForm {
		String name = u""_s, title = u""_s;
		String drop = u""_s;         // An item, or empty
		int health = 20, size = 16, speed = 1, touchDamage = 1, chance = 10;
		bool boss = false, withScript = false;
		bool sky = false, surface = false, caves = false, dungeon = false; // Where it appears by itself
		int color = 0x3070D0;
	};

	/** The names of the folders that have a mod. */
	static ArrayList<String>* getMods();
	/** The text files of a mod that can be edited. `mod.json` is the first. */
	static ArrayList<String>* getFiles(String mod);
	static String read(String mod, String path);
	/** Writes a file. JSON has to be readable. */
	static void write(String mod, String path, String text);

	static void createMod(String id, String name);
	/** Adds content with a first picture, unless there is already a picture with its name. */
	static void add(String mod, const ItemForm& form);
	static void add(String mod, const TileForm& form);
	static void add(String mod, const CreatureForm& form);
};

} // namespace dev
