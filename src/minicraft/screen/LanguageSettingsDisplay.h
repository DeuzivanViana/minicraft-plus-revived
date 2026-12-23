#pragma once

#include "minicraft/core/io/Localization.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class ListEntry;

class LanguageSettingsDisplay : public Display {
public:
	class CustomSelectEntry;

private:
	MapEntry<ArrayList<ListEntry*>*, Integer>* getEntries();

public:
	LanguageSettingsDisplay();

private:
	static void languageSelected(Localization::LocaleInformation* locale);

public:
	class CustomSelectEntry : public SelectEntry {
		LanguageSettingsDisplay* outer;
		bool selected;

	public:
		CustomSelectEntry(LanguageSettingsDisplay* outer, bool selected, String text, Action* onSelect, bool localize);
		int getColor(bool isSelected) override;
	};
};

} // namespace minicraft
