#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;

class OptionsMainMenuDisplay : public Display {
	bool prevHwaValue = false;

public:
	OptionsMainMenuDisplay();
	void tick(InputHandler* input) override;
	void onExit() override;
};

} // namespace minicraft
