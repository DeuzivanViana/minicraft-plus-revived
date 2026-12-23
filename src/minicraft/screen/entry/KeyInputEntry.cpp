#include "minicraft/screen/entry/KeyInputEntry.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"

namespace minicraft {

KeyInputEntry::KeyInputEntry(String key, Set<String>* duplicated) : SelectEntry(u""_s, (Action*)nullptr) {
	this->action = key.substring(0, key.indexOf(u";"_s));
	setMapping(key.substring(key.indexOf(u";"_s) + 1), duplicated);
}

void KeyInputEntry::setMapping(String mapping, Set<String>* duplicated) {
	this->mapping = mapping;

	StringBuilder* buffer = new StringBuilder();
	for (int spaces = 0; spaces < divide(Screen::w, Font::textWidth(u" "_s)) - action.length() - mapping.length(); spaces++) {
		buffer->append(u" "_s);
	}

	String newMapping = u""_s;
	for (String k : mapping.split(u"\\|"_s)) {
		if (duplicated->contains(k)) {
			k = Color::RED_CODE + k;
		}
		k = Color::GRAY_CODE + k + Color::WHITE_CODE;
		newMapping += k + u"|"_s;
	}

	this->mapping = newMapping.substring(0, newMapping.length() - 1);
	this->buffer = buffer->toString();
}

void KeyInputEntry::tick(InputHandler* input) {
	if (input->getMappedKey(u"c"_s)->isClicked() || input->getMappedKey(u"enter"_s)->isClicked()) {
		input->changeKeyBinding(action);
	} else if (input->getMappedKey(u"a"_s)->isClicked()) {
		// Add a binding, don't remove previous.
		input->addKeyBinding(action);
	}
}

int KeyInputEntry::getWidth() {
	return Screen::w;
}

String KeyInputEntry::toString() {
	return Localization::getLocalized(action, Array<Object*>()) + buffer + mapping;
}

} // namespace minicraft
