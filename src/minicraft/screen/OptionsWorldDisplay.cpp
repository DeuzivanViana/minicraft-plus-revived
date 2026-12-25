#include "minicraft/screen/OptionsWorldDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/mod/ui/MenuLayout.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/ControlsDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/KeyInputDisplay.h"
#include "minicraft/screen/LanguageSettingsDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/ModsDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

OptionsWorldDisplay::OptionsWorldDisplay() : Display(true) {
	prevHwaValue = unbox<bool>(Settings::get(u"hwa"_s));

	List<ListEntry*>* entries = getEntries();

	if (TutorialDisplayHandler::inTutorial()) {
		entries->add(new SelectEntry(u"minicraft.displays.options_world.skip_current_tutorial"_s, lambda<Action>([=, this]() {
			TutorialDisplayHandler::skipCurrent();
			Game::exitDisplay();
		})));
		entries->add(new BlankEntry());
		entries->add(new SelectEntry(u"minicraft.displays.options_world.turn_off_tutorials"_s, lambda<Action>([=, this]() {
			ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
			callbacks->add(new PopupDisplay::PopupActionCallback(
				u"select"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* popup) -> bool {
					TutorialDisplayHandler::turnOffTutorials();
					Executors::newCachedThreadPool()->submit(lambda<Runnable>([=, this]() {
						Game::exitDisplay();
						try {
							Thread::sleep((int64_t)50);
						} catch (InterruptedException* ignored) {
							(void)ignored;
						}
						Game::exitDisplay();
					}));
					return true;
				})));

			Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(u"minicraft.display.popup.title_confirm"_s, callbacks, 4),
				arrayCast<ListEntry*>(StringEntry::useLines(
					Color::RED, Array<String> {u"minicraft.displays.options_world.off_tutorials_confirm_popup"_s,
									u"minicraft.display.popup.enter_confirm"_s, u"minicraft.display.popup.escape_cancel"_s}))));
		})));
	}

	if (TutorialDisplayHandler::inQuests()) {
		entries->add(4, Settings::getEntry(u"showquests"_s));
	}

	TouchControls::addSettings(entries);
	entries = MenuLayout::arrange(u"options"_s, entries);

	menus =
		Array<Menu*> {(new Menu::Builder(false, 6, RelPos::LEFT, entries))->setTitle(u"minicraft.displays.options_world"_s)->createMenu()};
}

void OptionsWorldDisplay::tick(InputHandler* input) {
	if (!prevHwaValue && unbox<bool>(Settings::get(u"hwa"_s)) && FileHandler::OS.contains(u"windows"_s) && input->inputPressed(u"EXIT"_s)) {
		ArrayList<PopupDisplay::PopupActionCallback*>* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
		callbacks->add(new PopupDisplay::PopupActionCallback(
			u"SELECT"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=, this](Menu* m) -> bool {
				Game::exitDisplay(2);
				return true;
			})));
		Game::setDisplay(
			new PopupDisplay(new PopupDisplay::PopupConfig(u"minicraft.display.options_display.popup.hwa_warning.title"_s, callbacks, 2),
				Array<String> {u"minicraft.display.options_display.popup.hwa_warning.content"_s, u"minicraft.display.popup.escape_cancel"_s,
					u"minicraft.display.popup.enter_confirm"_s}));
		return;
	}

	Display::tick(input);
}

List<ListEntry*>* OptionsWorldDisplay::getEntries() {
	return new ArrayList<ListEntry*>(Arrays::asList<ListEntry*>(Array<ListEntry*> {Settings::getEntry(u"diff"_s),
		Settings::getEntry(u"fps"_s), Settings::getEntry(u"sound"_s), Settings::getEntry(u"autosave"_s), Settings::getEntry(u"hwa"_s),
		new SelectEntry(u"minicraft.display.options_display.change_key_bindings"_s,
			lambda<Action>([=, this]() { Game::setDisplay(new KeyInputDisplay()); })),
		new SelectEntry(u"minicraft.displays.controls"_s, lambda<Action>([=, this]() { Game::setDisplay(new ControlsDisplay()); })),
		new SelectEntry(u"minicraft.display.options_display.language"_s,
			lambda<Action>([=, this]() { Game::setDisplay(new LanguageSettingsDisplay()); })),
		new SelectEntry(u"minicraft.display.options_display.resource_packs"_s,
			lambda<Action>([=, this]() { Game::setDisplay(new ResourcePackDisplay()); })),
		new SelectEntry(u"minicraft.displays.mods"_s, lambda<Action>([=, this]() { Game::setDisplay(new ModsDisplay()); }))}));
}

void OptionsWorldDisplay::onExit() {
	new Save();
	Game::MAX_FPS = unbox<int>(Settings::get(u"fps"_s));
}

} // namespace minicraft
