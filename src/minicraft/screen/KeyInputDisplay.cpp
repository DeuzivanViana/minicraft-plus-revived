#include "minicraft/screen/KeyInputDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/KeyInputEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

Menu::Builder* KeyInputDisplay::builder = nullptr;

Array<KeyInputEntry*> KeyInputDisplay::getEntries() {
	Array<String> prefs = Game::input->getKeyPrefs();
	Array<KeyInputEntry*> entries = newArray<KeyInputEntry*>(prefs.length);
	HashSet<String>* duplicated = getDuplicatedMappings();

	for (int i = 0; i < entries.length; i++) {
		entries[i] = new KeyInputEntry(prefs[i], duplicated);
	}

	return entries;
}

HashSet<String>* KeyInputDisplay::getDuplicatedMappings() {
	HashSet<String>* existedMappings = new HashSet<String>();
	HashSet<String>* duplicated = new HashSet<String>();
	for (String pref : Game::input->getKeyPrefs()) {
		Array<String> mappings = pref.substring(pref.indexOf(u";"_s) + 1).split(u"\\|"_s);
		for (String mapping : mappings) {
			if (existedMappings->contains(mapping)) {
				duplicated->add(mapping);
			} else {
				existedMappings->add(mapping);
			}
		}
	}

	return duplicated;
}

KeyInputDisplay::KeyInputDisplay() : Display(true) {
	builder = (new Menu::Builder(false, 0, RelPos::CENTER, arrayCast<ListEntry*>(getEntries())))
				  ->setTitle(u"minicraft.displays.key_input.title"_s)
				  ->setPositioning(new Point(Screen::w / 2, Screen::h - Font::textHeight() * 5), RelPos::TOP);

	menus = Array<Menu*> {builder->createMenu()};
}

Array<TouchAction*> KeyInputDisplay::getTouchActions() {
	return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.add"_s, u"A"_s), new TouchAction(u"minicraft.touch.action.reset"_s, u"SHIFT-D"_s)};
}

void KeyInputDisplay::tick(InputHandler* input) {
	Display::tick(input); // ticks menu

	if (input->keyToChange != nullptr) {
		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			nullptr, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
				if (input->keyToChange == nullptr) {
					// the key has just been set, refreshes key bindings.
					menus[0] = builder->setEntries(arrayCast<ListEntry*>(getEntries()))
								   ->setSelection(menus[0]->getSelection(), menus[0]->getDispSelection())
								   ->createMenu();
					Game::exitDisplay();
					return true;
				}

				return false;
			})));

		Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(nullptr, callbacks, 4),
			arrayCast<ListEntry*>(
				StringEntry::useLines(Color::YELLOW, Array<String> {u"minicraft.displays.key_input.popup_display.press_key_sequence"_s}))));
	} else if (input->getMappedKey(u"shift-d"_s)->isClicked()) {
		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"select"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
				input->resetKeyBindings();
				menus[0] = builder->setEntries(arrayCast<ListEntry*>(getEntries()))
							   ->setSelection(menus[0]->getSelection(), menus[0]->getDispSelection())
							   ->createMenu();
				Game::exitDisplay();
				return true;
			})));

		Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(u"minicraft.display.popup.title_confirm"_s, callbacks, 4),
			arrayCast<ListEntry*>(StringEntry::useLines(
				Color::RED, Array<String> {u"minicraft.displays.key_input.popup_display.confirm_reset"_s,
								u"minicraft.display.popup.enter_confirm"_s, u"minicraft.display.popup.escape_cancel"_s}))));
	}
}

void KeyInputDisplay::render(Screen* screen) {
	screen->clear(0);
	Display::render(screen);

	Array<String> lines = Array<String> {Localization::getLocalized(u"minicraft.displays.key_input.display.help.0"_s, Array<Object*>()),
		Localization::getLocalized(u"minicraft.displays.key_input.display.help.1"_s, Array<Object*>()),
		Localization::getLocalized(u"minicraft.displays.key_input.display.help.2"_s, Array<Object*>()),
		Localization::getLocalized(
			u"minicraft.displays.key_input.display.help.3"_s, Array<Object*> {box(Game::input->getMapping(u"exit"_s))})};

	for (int i = 0; i < lines.length; i++) {
		Font::drawCentered(lines[i], screen, Screen::h - Font::textHeight() * (4 - i), Color::WHITE);
	}
}

} // namespace minicraft
