#pragma once

#include "minicraft/screen/Display.h"

namespace minicraft {

/** Shows the mods that are installed. Each one can be turned on or off, and archives can be added. */
class ModsDisplay : public Display {
	void refresh();

public:
	ModsDisplay();
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;
	/** Tells the player that some mods have an error, if there are any. */
	static void showErrors();
};

} // namespace minicraft
