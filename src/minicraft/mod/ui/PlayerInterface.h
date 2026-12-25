#pragma once

#include "minicraft/mod/ui/ModUi.h"

namespace minicraft {

/** What the interfaces of mods keep for each player. `Guest::exchange` changes the current one. */
class PlayerInterface : public Object {
public:
	static PlayerInterface* current;

	ModUi* hud = nullptr; // What a mod adds to the status display, or null
	UiMemory* hudMemory = new UiMemory();
	int hudWidth = 288; // Of the last picture
};

} // namespace minicraft
