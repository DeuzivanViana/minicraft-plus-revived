#pragma once

#include "minicraft/mod/ContentMod.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Display;
class TouchArrangement;

/** Decides which mod shows what. If several mods want to show the same, the first one in the order of the Mods screen does. */
class ModInterface {
	ModInterface();

public:
	/** The screens of the game that a mod can replace, by the names of the functions of scripts. Null for any other. */
	static String nameOf(Display* display);
	/** The mod whose interface has a function, or null. */
	static ContentMod* find(String function);
	/** The screen of a mod that stands for a screen of the game, or the same screen if there is none. */
	static Display* replace(Display* display);

	/** What a mod does not show because one before it does: a text like "First: chest, hud", or an empty one. */
	static String describeConflicts(ContentMod* mod);

	/** Where a mod wants the buttons of a touch screen, or null. */
	static TouchArrangement* getTouchArrangement();

	/** Gives the keys of the mods to the input, after the list of mods changed. */
	static void updateKeys();
	/** The keys of all mods, in a fixed order. */
	static ArrayList<ContentMod::Key*>* getKeys();
	/** Another number after each change of the keys. */
	static int getKeysVersion();
	/** Lets mods act on their keys and describe the status display of the current player. Has to be called after the tick of the input. */
	static void tick();
	/** Taps what a mod shows in the status display of the current player, at a place of a display. Returns false if nothing is there. */
	static bool tapHud(int x, int y);
};

} // namespace minicraft
