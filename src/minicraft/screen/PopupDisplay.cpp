#include "minicraft/screen/PopupDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

PopupDisplay::PopupDisplay(PopupDisplay::PopupConfig* config, Array<String> messages) : PopupDisplay(config, false, messages) {}

PopupDisplay::PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, Array<String> messages)
	: PopupDisplay(config, clearScreen, true, messages) {}

PopupDisplay::PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, bool menuFrame, Array<String> messages)
	: PopupDisplay(config, clearScreen, menuFrame, arrayCast<ListEntry*>(StringEntry::useLines(messages))) {}

PopupDisplay::PopupDisplay(PopupDisplay::PopupConfig* config, Array<ListEntry*> entries) : PopupDisplay(config, false, entries) {}

PopupDisplay::PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, Array<ListEntry*> entries)
	: PopupDisplay(config, clearScreen, true, entries) {}

PopupDisplay::PopupDisplay(PopupDisplay::PopupConfig* config, bool clearScreen, bool menuFrame, Array<ListEntry*> entries)
	: Display(clearScreen, true) {
	Menu::Builder* builder = new Menu::Builder(menuFrame, 0, RelPos::CENTER, entries);

	if (config != nullptr) {
		if (config->title != nullptr) {
			builder->setTitle(config->title);
		}

		this->callbacks = config->callbacks;
	} else {
		this->callbacks = nullptr;
	}

	if (Stream<ListEntry*>::of(entries)->anyMatch(
			lambda<Predicate<ListEntry*>>([=, this](ListEntry* e) -> bool { return instanceOf<InputEntry>(e); }))) {
		onScreenKeyboardMenu = OnScreenKeyboardMenu::checkAndCreateMenu();
	}
	if (onScreenKeyboardMenu == nullptr) {
		menus = Array<Menu*> {builder->createMenu()};
	} else {
		menus = Array<Menu*> {onScreenKeyboardMenu, builder->createMenu()};
	}
}

void PopupDisplay::render(Screen* screen) {
	Display::render(screen);
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->render(screen);
	}
}

void PopupDisplay::tick(InputHandler* input) {
	bool acted = false; // Checks if typing action is needed to be handled.
	bool takeExitHandle = true;
	bool handleMenu = false;
	if (onScreenKeyboardMenu == nullptr) {
		if (!tickCallbacks(input)) {
			Display::tick(input);
		} // Continues with this if no callback returns true.
	} else {
		try {
			onScreenKeyboardMenu->tick(input);
		} catch (OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted* e) {
			(void)e;
			acted = true;
		} catch (OnScreenKeyboardMenu::OnScreenKeyboardMenuBackspaceButtonActed* e) {
			(void)e;
			takeExitHandle = false;
			acted = true;
		}

		if (takeExitHandle && input->inputPressed(u"exit"_s)) {
			Game::exitDisplay();
			return;
		}

		if (instanceOf<InputEntry>(menus[1]->getCurEntry())) {
			if (input->buttonPressed(ControllerButton::X)) { // Hide the keyboard.
				onScreenKeyboardMenu->setVisible(!onScreenKeyboardMenu->isVisible());
				if (!onScreenKeyboardMenu->isVisible()) {
					selection = 1;
				} else {
					selection = 0;
				}
			}

			if (!acted) {
				handleMenu = true;
			}
		} else if (selection == 0) {
			onScreenKeyboardMenu->setVisible(false);
			selection = 1;
			handleMenu = true;
		} else {
			handleMenu = true;
		}

		if (handleMenu) {
			if (!tickCallbacks(input)) {
				menus[1]->tick(input);
			}
		} // Continues with this if no callback returns true.
	}
}

bool PopupDisplay::tickCallbacks(InputHandler* input) {
	if (callbacks != nullptr) {
		for (PopupDisplay::PopupActionCallback* callback : *callbacks) {
			if (callback->key == nullptr || input->getMappedKey(callback->key)->isClicked()) {
				if (callback->callback != nullptr && callback->callback->acts(menus[0])) {
					// This overrides the original #tick check.
					return true;
				}
			}
		}
	}

	return false;
}

PopupDisplay::PopupActionCallback::PopupActionCallback(String key, PopupDisplay::PopupActionCallback::ActionCallback* callback) {
	this->key = key;
	this->callback = callback;
}

PopupDisplay::PopupConfig::PopupConfig(String title, ArrayList<PopupDisplay::PopupActionCallback*>* callbacks, int entrySpacing) {
	this->title = title;
	this->callbacks = callbacks;
	this->entrySpacing = entrySpacing;
}

} // namespace minicraft
