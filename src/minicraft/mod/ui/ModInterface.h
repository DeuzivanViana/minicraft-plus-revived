#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ContentMod;
class Display;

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
};

} // namespace minicraft
