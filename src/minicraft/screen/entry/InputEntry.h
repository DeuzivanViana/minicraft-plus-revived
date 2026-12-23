#pragma once

#include "minicraft/screen/entry/ListEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ChangeListener;
class ClipboardHandler;
class InputHandler;
class Screen;

class InputEntry : public ListEntry {
	String prompt;
	String regex;
	int maxLength = 0;
	String userInput;
	ChangeListener* listener = nullptr;
	ClipboardHandler* clipboardHandler = nullptr;

public:
	explicit InputEntry(String prompt);
	InputEntry(String prompt, String regex, int maxLen);
	InputEntry(String prompt, String regex, int maxLen, String initValue);
	void tick(InputHandler* input) override;
	virtual String getUserInput();
	String toString() override;
	void render(Screen* screen, int x, int y, bool isSelected) override;
	virtual bool isValid();
	void setChangeListener(ChangeListener* l);
	using ListEntry::render;
};

} // namespace minicraft
