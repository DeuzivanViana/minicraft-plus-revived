#include "minicraft/screen/Display.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

Display::Display() : Display(newArray<Menu*>(0)) {}

Display::Display(Array<Menu*> menus) : Display(false, true, menus) {}

Display::Display(bool clearScreen) : Display(clearScreen, true, newArray<Menu*>(0)) {}

Display::Display(bool clearScreen, Array<Menu*> menus) : Display(clearScreen, true, menus) {}

Display::Display(bool clearScreen, bool canExit) : Display(clearScreen, canExit, newArray<Menu*>(0)) {}

Display::Display(bool clearScreen, bool canExit, Array<Menu*> menus) {
	this->menus = menus;
	this->canExit = canExit;
	this->clearScreen = clearScreen;
	selection = 0;
}

void Display::init(Display* parent) {
	if (!setParent) {
		setParent = true;
		this->parent = parent;
	}
}

void Display::onExit() {}

Display* Display::getParent() {
	return parent;
}

void Display::tick(InputHandler* input) {
	if (canExit && input->inputPressed(u"exit"_s)) {
		Game::exitDisplay();
		return;
	}

	if (menus.length == 0) {
		return;
	}

	bool changedSelection = false;

	if (menus.length > 1
		&& menus[selection]
			->isSelectable()) { // If menu set is unselectable, it must have been intentional, so prevent the user from setting it back.
		int prevSel = selection;

		String shift = instanceOf<ArrayEntry>(menus[selection]->getCurEntry()) ? u"shift+"_s : u""_s;
		if (input->getMappedKey(shift + u"cursor-left"_s)->isClicked() || input->leftTriggerPressed()) {
			selection--;
		}
		if (input->getMappedKey(shift + u"cursor-right"_s)->isClicked() || input->rightTriggerPressed()) {
			selection++;
		}

		if (prevSel != selection) {
			Sound::play(u"select"_s);

			int delta = selection - prevSel;
			selection = prevSel;
			do {
				selection += delta;
				if (selection < 0) {
					selection = menus.length - 1;
				}
				selection = modulo(selection, menus.length);
			} while (!menus[selection]->isSelectable() && selection != prevSel);

			changedSelection = prevSel != selection;
		}

		if (changedSelection) {
			onSelectionChange(prevSel, selection);
		}
	}

	if (!changedSelection) {
		menus[selection]->tick(input);
	}
}

void Display::onSelectionChange(int oldSel, int newSel) {
	selection = newSel;
}

void Display::render(Screen* screen) {
	if (clearScreen) {
		screen->clear(0);
	} else if (setParent && parent != nullptr) {
		parent->render(screen); // Renders the parent display as background.
	}

	if (menus.length == 0) {
		return;
	}

	int idx = selection;
	do {
		idx++;
		idx = modulo(idx, menus.length);
		if (menus[idx]->shouldRender()) {
			menus[idx]->render(screen);
		}
	} while (idx != selection);
}

} // namespace minicraft
