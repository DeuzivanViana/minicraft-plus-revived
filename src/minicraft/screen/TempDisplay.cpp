#include "minicraft/screen/TempDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/util/MyUtils.h"

namespace minicraft {

TempDisplay::TempDisplay(int milliDelay) {
	this->milliDelay = milliDelay;
}

TempDisplay::TempDisplay(int milliDelay, Array<Menu*> menus) : Display(menus) {
	this->milliDelay = milliDelay;
}

TempDisplay::TempDisplay(int milliDelay, bool clearScreen) : Display(clearScreen) {
	this->milliDelay = milliDelay;
}

TempDisplay::TempDisplay(int milliDelay, bool clearScreen, Array<Menu*> menus) : Display(clearScreen, menus) {
	this->milliDelay = milliDelay;
}

TempDisplay::TempDisplay(int milliDelay, bool clearScreen, bool canExit) : Display(clearScreen, canExit) {
	this->milliDelay = milliDelay;
}

TempDisplay::TempDisplay(int milliDelay, bool clearScreen, bool canExit, Array<Menu*> menus) : Display(clearScreen, canExit, menus) {
	this->milliDelay = milliDelay;
}

void TempDisplay::init(Display* parent) {
	Display::init(parent);

	(new Thread(lambda<Runnable>([=, this]() {
		MyUtils::sleep(milliDelay);
		if (Game::getDisplay() == this) {
			Game::exitDisplay();
		}
	})))->start();
}

} // namespace minicraft
