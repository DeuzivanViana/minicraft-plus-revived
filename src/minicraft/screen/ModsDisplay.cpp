#include "minicraft/screen/ModsDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/Mod.h"
#include "minicraft/mod/ModReload.h"
#include "minicraft/mod/ModSource.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/BooleanEntry.h"
#include "minicraft/screen/entry/ChangeListener.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/core/Action.h"
#include "platform/FileDialog.h"

namespace minicraft {

static String localize(String key) {
	return Localization::getLocalized(key, Array<Object*>());
}

static void showMessage(String title, String message) {
	Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(title, nullptr, 0), arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, false, Array<String> {message}))));
}

/** The name of a mod, in a color that shows its state. */
class ModEntry : public SelectEntry {
	ContentMod* mod;

public:
	ModEntry(ContentMod* mod, Action* onSelect) : SelectEntry(mod->name + u" "_s + mod->version, onSelect, false), mod(mod) {}
	int getColor(bool isSelected) override {
		if (!mod->error.isEmpty()) {
			return isSelected ? Color::RED : Color::get(1, 150, 40, 40);
		}
		return mod->enabled ? SelectEntry::getColor(isSelected) : Color::DARK_GRAY;
	}
};

class BuiltInEntry : public SelectEntry {
	Mod* mod;

public:
	BuiltInEntry(Mod* mod, Action* onSelect) : SelectEntry(mod->getName(), onSelect, false), mod(mod) {}
	int getColor(bool isSelected) override { return mod->isEnabled() ? SelectEntry::getColor(isSelected) : Color::DARK_GRAY; }
};

/** One mod: what it is, what is wrong with it, and what can be done with it. */
static Display* createDetails(ContentMod* mod) {
	auto* entries = new ArrayList<ListEntry*>();
	String text = mod->error.isEmpty() ? mod->description : mod->error;
	if (!text.isEmpty()) {
		for (StringEntry* line : StringEntry::useLines(mod->error.isEmpty() ? Color::GRAY : Color::RED, false, Array<String> {text})) {
			entries->add(line);
		}
		entries->add(new BlankEntry());
	}
	String conflicts = ModInterface::describeConflicts(mod);
	if (!conflicts.isEmpty()) {
		for (StringEntry* line : StringEntry::useLines(Color::YELLOW, false, Array<String> {localize(u"minicraft.displays.mods.conflicts"_s), conflicts})) {
			entries->add(line);
		}
		entries->add(new BlankEntry());
	}
	auto* enabled = new BooleanEntry(u"minicraft.displays.mods.enabled"_s, mod->enabled);
	enabled->setChangeAction(lambda<ChangeListener>([=](Object* value) {
		try {
			ContentMods::setEnabled(mod, unbox<bool>(value));
		} catch (IOException* e) {
			showMessage(mod->name, e->getMessage());
		}
	}));
	entries->add(enabled);
	if (!mod->file->isDirectory()) {
		entries->add(new SelectEntry(u"minicraft.displays.mods.delete"_s, lambda<Action>([=]() {
			auto* callbacks = new ArrayList<PopupDisplay::PopupActionCallback*>();
			callbacks->add(new PopupDisplay::PopupActionCallback(u"SELECT"_s, lambda<PopupDisplay::PopupActionCallback::ActionCallback>([=](Menu*) -> bool {
				Game::exitDisplay(2);
				try {
					ContentMods::remove(mod);
				} catch (IOException* e) {
					showMessage(mod->name, e->getMessage());
				}
				return true;
			})));
			Game::setDisplay(new PopupDisplay(new PopupDisplay::PopupConfig(u"minicraft.display.popup.title_confirm"_s, callbacks, 4),
				Array<String> {u"minicraft.displays.mods.delete.confirm"_s, u"minicraft.display.popup.enter_confirm"_s, u"minicraft.display.popup.escape_cancel"_s}));
		})));
	}
	return new Display(true, true, Array<Menu*> {(new Menu::Builder(false, 4, RelPos::CENTER, entries))->setTitle(mod->name)->createMenu()});
}

/** A mod that was compiled into the game. It starts and stops at once. */
static Display* createDetails(Mod* mod) {
	auto* entries = new ArrayList<ListEntry*>();
	for (StringEntry* line : StringEntry::useLines(Color::GRAY, false, Array<String> {mod->getDescription(), localize(u"minicraft.displays.mods.built_in"_s)})) {
		entries->add(line);
	}
	entries->add(new BlankEntry());
	auto* enabled = new BooleanEntry(u"minicraft.displays.mods.enabled"_s, mod->isEnabled());
	enabled->setChangeAction(lambda<ChangeListener>([=](Object* value) {
		try {
			ModLoader::setEnabled(mod, unbox<bool>(value));
		} catch (IOException* e) {
			showMessage(mod->getName(), e->getMessage());
		}
	}));
	entries->add(enabled);
	return new Display(true, true, Array<Menu*> {(new Menu::Builder(false, 4, RelPos::CENTER, entries))->setTitle(mod->getName())->createMenu()});
}

/** Loads the mods again and leaves the menus that are above the one of the mods, and that one too if it is asked for. */
static void reload(int displaysToLeave) {
	switch (ModReload::run()) {
		case ModReload::Result::Reopening: return; // The world replaces all menus.
		case ModReload::Result::SaveFailed: showMessage(localize(u"minicraft.displays.mods"_s), localize(u"minicraft.notification.save_failed"_s)); return;
		case ModReload::Result::Applied: break;
	}
	if (displaysToLeave > 0) {
		Game::exitDisplay(displaysToLeave);
	}
	ModsDisplay::showErrors();
}

/** Asks first if other players would have to leave. */
static void askToReload(bool leave) {
	if (!ModReload::isWorldOpen() || !Host::hasGuests()) {
		reload(leave ? 1 : 0);
		return;
	}
	auto* entries = new ArrayList<ListEntry*>();
	for (StringEntry* line : StringEntry::useLines(Color::WHITE, false, Array<String> {localize(u"minicraft.displays.mods.reload.guests"_s)})) {
		entries->add(line);
	}
	entries->add(new BlankEntry());
	entries->add(new SelectEntry(u"minicraft.displays.mods.reload.now"_s, lambda<Action>([]() { reload(0); })));
	entries->add(new SelectEntry(u"minicraft.displays.mods.reload.later"_s, lambda<Action>([=]() { Game::exitDisplay(leave ? 2 : 1); })));
	Game::setDisplay(new Display(true, true, Array<Menu*> {(new Menu::Builder(false, 4, RelPos::CENTER, entries))->setTitle(u"minicraft.displays.mods"_s)->createMenu()}));
}

ModsDisplay::ModsDisplay() : Display(true, true) {
	refresh();
}

void ModsDisplay::refresh() {
	auto* entries = new ArrayList<ListEntry*>();
	entries->add(new SelectEntry(u"minicraft.displays.mods.import"_s, lambda<Action>([]() {
		platform::FileDialog::show(localize(u"minicraft.displays.mods"_s), u"zip"_s);
	})));
	entries->add(new SelectEntry(u"minicraft.displays.mods.reload"_s, lambda<Action>([this]() {
		askToReload(false);
		refresh();
	})));
	for (Mod* mod : *ModLoader::getAll()) {
		entries->add(new BuiltInEntry(mod, lambda<Action>([=]() { Game::setDisplay(createDetails(mod)); })));
	}
	shownMods = ContentMods::getAll();
	shownCount = shownMods->size();
	for (ContentMod* mod : *shownMods) {
		entries->add(new ModEntry(mod, lambda<Action>([=]() { Game::setDisplay(createDetails(mod)); })));
	}
	int selected = menus.length == 0 ? 0 : Math::min(menus[0]->getSelection(), entries->size() - 1);
	menus = Array<Menu*> {(new Menu::Builder(false, 2, RelPos::CENTER, entries))
							  ->setPositioning(new Point(Screen::w / 2, 32), RelPos::BOTTOM)
							  ->setDisplayLength(Math::min(entries->size(), 10))
							  ->setSelection(selected)
							  ->createMenu()};
}

void ModsDisplay::tick(InputHandler* input) {
	if (shownMods != ContentMods::getAll() || shownCount != shownMods->size()) {
		refresh(); // One was deleted, or all were loaded again.
	}
	if (platform::FileDialog::Result* result = platform::FileDialog::poll(ModSource::MAX_ARCHIVE_SIZE)) {
		String error = result->error;
		if (error == nullptr) {
			try {
				ContentMods::importArchive(result->file->bytes);
				refresh();
			} catch (IOException* e) {
				error = e->getMessage();
			}
		}
		if (error != nullptr) {
			showMessage(localize(u"minicraft.displays.mods.import.failed"_s), error);
		}
	}
	if (input->inputPressed(u"exit"_s) && ContentMods::hasChanges() && ModReload::canRun()) {
		askToReload(true);
		return;
	}
	Display::tick(input);
}

void ModsDisplay::render(Screen* screen) {
	Display::render(screen);
	Font::drawCentered(localize(u"minicraft.displays.mods"_s), screen, 8, Color::WHITE);
	if (ContentMods::getAll()->isEmpty() && ModLoader::getAll()->isEmpty()) {
		Font::drawCentered(localize(u"minicraft.displays.mods.none"_s), screen, Screen::h / 2, Color::DARK_GRAY);
	}
	if (ContentMods::hasChanges()) {
		Font::drawCentered(localize(u"minicraft.displays.mods.restart"_s), screen, Screen::h - 12, Color::YELLOW);
	}
}

void ModsDisplay::showErrors() {
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (!mod->error.isEmpty()) {
			showMessage(localize(u"minicraft.displays.mods"_s), localize(u"minicraft.displays.mods.errors"_s));
			return;
		}
	}
}

} // namespace minicraft
