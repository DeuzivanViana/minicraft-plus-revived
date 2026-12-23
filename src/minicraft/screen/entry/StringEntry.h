#pragma once

#include "minicraft/screen/entry/ListEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;

// an unselectable line.
class StringEntry : public ListEntry {
	static int DEFAULT_COLOR;
	String text;
	int color = 0;
	bool localize = false;

public:
	/**
	 *
	 */
	static Array<StringEntry*> useLines(Array<String> lines);
	static Array<StringEntry*> useLines(int color, Array<String> lines);
	static Array<StringEntry*> useLines(int color, bool localize, Array<String> lines);
	explicit StringEntry(String text);
	StringEntry(String text, bool localize);
	StringEntry(String text, int color);
	StringEntry(String text, int color, bool localize);
	void setText(String text);
	void tick(InputHandler* input) override;
	int getColor(bool isSelected) override;
	String toString() override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
