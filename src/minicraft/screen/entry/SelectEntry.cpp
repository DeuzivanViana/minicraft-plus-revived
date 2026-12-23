#include "minicraft/screen/entry/SelectEntry.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Font.h"

namespace minicraft {

SelectEntry::SelectEntry(String text, Action* onSelect) : SelectEntry(text, onSelect, true) {}

SelectEntry::SelectEntry(String text, Action* onSelect, bool localize) {
	this->onSelect = onSelect;
	this->text = text;
	this->localize = localize;
}

void SelectEntry::setText(String text) {
	this->text = text;
}

String SelectEntry::getText() {
	return text;
}

void SelectEntry::tick(InputHandler* input) {
	if (input->inputPressed(u"select"_s) && onSelect != nullptr) {
		Sound::play(u"confirm"_s);
		onSelect->act();
	}
}

int SelectEntry::getWidth() {
	return Font::textWidth(toString());
}

String SelectEntry::toString() {
	return localize ? Localization::getLocalized(text, Array<Object*>()) : text;
}

} // namespace minicraft
