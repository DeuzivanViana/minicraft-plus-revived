#include "minicraft/screen/LanguageSettingsDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

MapEntry<ArrayList<ListEntry*>*, Integer>* LanguageSettingsDisplay::getEntries() {
	Array<Localization::LocaleInformation*> locales = Localization::getLocales();
	ArrayList<Localization::LocaleInformation*>* list =
		new ArrayList<Localization::LocaleInformation*>(Arrays::asList<Localization::LocaleInformation*>(locales));
	list->sort(lambda<Comparator<Localization::LocaleInformation*>>(
		[=, this](Localization::LocaleInformation* a, Localization::LocaleInformation* b) -> int {
			// Debug language is always on top.
			if (a->locale->equals(Localization::DEBUG_LOCALE)) {
				return -1;
			}
			if (b->locale->equals(Localization::DEBUG_LOCALE)) {
				return 1;
			}
			return a->toString().compareTo(b->toString());
		}));
	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
	int count = 0;
	int index = 0;
	// Getting the list of entries by the list of available languages.
	for (Localization::LocaleInformation* locale : *list) {
		bool selected = Localization::getSelectedLanguage() == locale;
		if (selected) {
			index = count;
		}
		entries->add(
			new CustomSelectEntry(this, selected, locale->toString(), lambda<Action>([=, this]() { languageSelected(locale); }), false));
		count++;
	}

	return new SimpleEntry<ArrayList<ListEntry*>*, Integer>(entries, Integer(index));
}

LanguageSettingsDisplay::LanguageSettingsDisplay() : Display(true) {
	MapEntry<ArrayList<ListEntry*>*, Integer>* entries = getEntries();
	menus = Array<Menu*> {(new Menu::Builder(false, 2, RelPos::CENTER, entries->getKey()))
			->setTitle(u"minicraft.displays.language_settings.title"_s)
			->setSelectable(true)
			->setPositioning(new Point(Screen::w / 2, 10), RelPos::BOTTOM)
			->setSize(Screen::w, Screen::h - 30)
			->setSelection(entries->getValue())
			->createMenu()};
}

void LanguageSettingsDisplay::languageSelected(Localization::LocaleInformation* locale) {
	Localization::changeLanguage(locale->locale);
	ContentMods::updateLanguage();
	Game::exitDisplay();
}

LanguageSettingsDisplay::CustomSelectEntry::CustomSelectEntry(
	LanguageSettingsDisplay* outer, bool selected, String text, Action* onSelect, bool localize)
	: SelectEntry(text, onSelect, localize), outer(outer), selected(selected) {}

int LanguageSettingsDisplay::CustomSelectEntry::getColor(bool isSelected) {
	if (selected) {
		return isSelected ? Color::GREEN : Color::tint(Color::GRAY, 1, true);
	}
	return SelectEntry::getColor(isSelected);
}

} // namespace minicraft
