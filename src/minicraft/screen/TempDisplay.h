#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Menu;

class TempDisplay : public Display {
	int milliDelay = 0;

public:
	explicit TempDisplay(int milliDelay);
	TempDisplay(int milliDelay, Array<Menu*> menus);
	TempDisplay(int milliDelay, bool clearScreen);
	TempDisplay(int milliDelay, bool clearScreen, Array<Menu*> menus);
	TempDisplay(int milliDelay, bool clearScreen, bool canExit);
	TempDisplay(int milliDelay, bool clearScreen, bool canExit, Array<Menu*> menus);
	void init(Display* parent) override;
};

} // namespace minicraft
