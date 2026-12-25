#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

/** Loads the mods again while the game runs. A world that is open is saved, closed and opened again, because it is full of their content. */
class ModReload {
public:
	enum class Result {
		Applied,
		Reopening,  // The world is being loaded, which takes some ticks
		SaveFailed, // Nothing was changed
	};

	static bool isWorldOpen();
	/** Whether this is a moment for it: not while a world is loading or the player is dead. */
	static bool canRun();
	/** Only between two ticks or from the menus of the player of this device. Guests have to leave. */
	static Result run();
};

} // namespace minicraft
