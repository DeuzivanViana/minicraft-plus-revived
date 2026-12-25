#pragma once

#include "minicraft/screen/Display.h"

namespace minicraft {

/** Opens the world to the local network, and shows what guests need to join it. */
class HostDisplay : public Display {
	int shownGuests = -1;
	void refresh();

public:
	HostDisplay();
	void tick(InputHandler* input) override;
};

} // namespace minicraft
