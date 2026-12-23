#pragma once

#include "minicraft/screen/entry/ListEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class InputHandler;

class SelectEntry : public ListEntry {
	Action* onSelect = nullptr;
	String text;
	bool localize = false;

public:
	/**
	 * Creates a new entry which acts as a button.
	 * Can do an action when it is selected.
	 * Localizes the provided string.
	 * @param text Text displayed on this entry
	 * @param onSelect Action which happens when the entry is selected
	 */
	SelectEntry(String text, Action* onSelect);
	SelectEntry(String text, Action* onSelect, bool localize);

	/**
	 * Changes the text of the entry.
	 * @param text new text
	 */
	void setText(String text);
	String getText();
	void tick(InputHandler* input) override;
	int getWidth() override;
	String toString() override;
};

} // namespace minicraft
