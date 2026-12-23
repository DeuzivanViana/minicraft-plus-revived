#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;

class BookDisplay : public Display {
	// null characters "\0" denote page breaks.
	static constexpr String defaultBook = u"This book has no text."_s;
	static constexpr int spacing = 3;
	static constexpr int minX = 15;
	static constexpr int maxX = 15 + 8 * 32;
	static constexpr int minY = 8 * 5;
	static constexpr int maxY = 8 * 5 + (8 << 4);

	// First array is page and second is line.
	Array<Array<String>> lines;
	int page = 0;
	bool hasTitle = false;
	bool showPageCount = false;
	int pageOffset = 0;

public:
	explicit BookDisplay(String book);
	BookDisplay(String book, bool hasTitle);

private:
	void turnPage(int dir);

public:
	void tick(InputHandler* input) override;
	/** Turns the page. */
	String tap(int x, int y) override;
};

} // namespace minicraft
