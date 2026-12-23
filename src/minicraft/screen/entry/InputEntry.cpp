#include "minicraft/screen/entry/InputEntry.h"

#include "minicraft/core/io/ClipboardHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/entry/ChangeListener.h"

namespace minicraft {

InputEntry::InputEntry(String prompt) : InputEntry(prompt, (String) nullptr, 0) {}

InputEntry::InputEntry(String prompt, String regex, int maxLen) : InputEntry(prompt, regex, maxLen, u""_s) {}

InputEntry::InputEntry(String prompt, String regex, int maxLen, String initValue) {
	clipboardHandler = new ClipboardHandler();
	this->prompt = prompt;
	this->regex = regex;
	this->maxLength = maxLen;

	userInput = initValue;
}

void InputEntry::tick(InputHandler* input) {
	String prev = userInput;
	userInput = input->addKeyTyped(userInput, regex);
	if (!prev.equals(userInput) && listener != nullptr) {
		listener->onChange(box(userInput));
	}

	if (maxLength > 0 && userInput.length() > maxLength) {
		userInput = userInput.substring(0, maxLength);
	} // truncates extra
	if (input->getMappedKey(u"CTRL-V"_s)->isClicked()) {
		userInput = userInput + clipboardHandler->getClipboardContents();
	}
	if (!userInput.equals(u""_s)) {
		if (input->getMappedKey(u"CTRL-C"_s)->isClicked()) {
			clipboardHandler->setClipboardContents(userInput);
		}
		if (input->getMappedKey(u"CTRL-X"_s)->isClicked()) {
			clipboardHandler->setClipboardContents(userInput);
			userInput = u""_s;
		}
	}
}

String InputEntry::getUserInput() {
	return userInput;
}

String InputEntry::toString() {
	return Localization::getLocalized(prompt, Array<Object*>()) + (prompt.length() == 0 ? u""_s : u": "_s) + userInput;
}

void InputEntry::render(Screen* screen, int x, int y, bool isSelected) {
	Font::draw(toString(), screen, x, y, isValid() ? isSelected ? Color::GREEN : COL_UNSLCT : Color::RED);
}

bool InputEntry::isValid() {
	return userInput.matches(regex);
}

void InputEntry::setChangeListener(ChangeListener* l) {
	listener = l;
}

} // namespace minicraft
