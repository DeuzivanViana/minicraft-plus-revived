#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class PlayerDeathDisplay : public Display {
public:
	// this is an IMPORTANT bool, determines if the user should respawn or not. :)
	static bool shouldRespawn;
	PlayerDeathDisplay();
};

} // namespace minicraft
