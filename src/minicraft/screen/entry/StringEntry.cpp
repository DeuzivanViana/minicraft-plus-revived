#include "minicraft/screen/entry/StringEntry.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

int StringEntry::DEFAULT_COLOR = 0;

void StringEntry::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	ListEntry::initClass();
	Color::initClass();

	DEFAULT_COLOR = Color::WHITE;
}

Array<StringEntry*> StringEntry::useLines(Array<String> lines) {
	return useLines(DEFAULT_COLOR, lines);
}

Array<StringEntry*> StringEntry::useLines(int color, Array<String> lines) {
	return useLines(color, true, lines);
}

Array<StringEntry*> StringEntry::useLines(int color, bool localize, Array<String> lines) {
	ArrayList<String>* lns = new ArrayList<String>();
	for (String l : lines) {
		lns->addAll(Arrays::asList<String>(
			Font::getLines(localize ? Localization::getLocalized(l, Array<Object*>()) : l, Screen::w - 20, Screen::h * 2, 0)));
	}
	Array<StringEntry*> entries = newArray<StringEntry*>(lns->size());
	for (int i = 0; i < lns->size(); i++) {
		entries[i] = new StringEntry(lns->get(i), color, false);
	}

	return entries;
}

StringEntry::StringEntry(String text) : StringEntry(text, DEFAULT_COLOR) {}

StringEntry::StringEntry(String text, bool localize) : StringEntry(text, DEFAULT_COLOR, localize) {}

StringEntry::StringEntry(String text, int color) : StringEntry(text, color, true) {}

StringEntry::StringEntry(String text, int color, bool localize) {
	setSelectable(false);
	this->text = text;
	this->localize = localize;
	this->color = color;
}

void StringEntry::setText(String text) {
	this->text = text;
}

void StringEntry::tick(InputHandler* input) {}

int StringEntry::getColor(bool isSelected) {
	return color;
}

String StringEntry::toString() {
	return localize ? Localization::getLocalized(text, Array<Object*>()) : text;
}

} // namespace minicraft
