#include "minicraft/screen/BookDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

BookDisplay::BookDisplay(String book) : BookDisplay(book, false) {}

BookDisplay::BookDisplay(String book, bool hasTitle) {
	// this(book, hasTitle, !hasTitle); }
	//public BookDisplay(String book, boolean hasTitle, boolean hideCountIfOnePage) {
	page = 0;

	if (book == nullptr) {
		book = defaultBook;
		hasTitle = false;
	}

	this->hasTitle = hasTitle;

	ArrayList<Array<String>>* pages = new ArrayList<Array<String>>();
	Array<String> splitContents = book.split(u"\0"_s);
	for (String content : splitContents) {
		Array<String> remainder = Array<String> {content};
		while (remainder[remainder.length - 1].length() > 0) {
			remainder = Font::getLines(remainder[remainder.length - 1], maxX - minX, maxY - minY, spacing, true);
			pages->add(Arrays::copyOf(remainder, remainder.length - 1)); // Removes the last element of remainder, which is the leftover.
		}
	}

	lines = pages->toArray(newArray<Array<String>>(pages->size()));

	showPageCount = hasTitle || lines.length != 1;
	pageOffset = showPageCount ? 1 : 0;

	Menu::Builder* builder = new Menu::Builder(true, spacing, RelPos::CENTER, Array<ListEntry*>());

	Menu* pageCount = builder->setPositioning(new Point(Screen::w / 2, 0), RelPos::BOTTOM)
						  ->setEntries(arrayCast<ListEntry*>(StringEntry::useLines(
							  Color::BLACK, Array<String> {u"Page"_s, hasTitle ? u"Title"_s : u"1/"_s + lines.length})))
						  ->setSelection(1)
						  ->createMenu();
	// The small rect for the title

	builder->setPositioning(new Point(Screen::w / 2, pageCount->getBounds()->getBottom() + spacing), RelPos::BOTTOM)
		->setSize(maxX - minX + MinicraftImage::boxWidth * 2, maxY - minY + MinicraftImage::boxWidth * 2)
		->setShouldRender(false);

	menus = newArray<Menu*>(lines.length + pageOffset);
	if (showPageCount) {
		menus[0] = pageCount;
	}
	for (int i = 0; i < lines.length; i++) {
		menus[i + pageOffset] = builder->setEntries(arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, lines[i])))->createMenu();
	}

	menus[page + pageOffset]->shouldRender_ = true;
}

void BookDisplay::turnPage(int dir) {
	if (page + dir >= 0 && page + dir < lines.length) {
		menus[page + pageOffset]->shouldRender_ = false;
		page += dir;
		if (showPageCount) {
			menus[0]->updateSelectedEntry(
				new StringEntry(page == 0 && hasTitle ? u"Title"_s : (page + 1) + u"/"_s + lines.length, Color::BLACK));
		}
		menus[page + pageOffset]->shouldRender_ = true;
	}
}

String BookDisplay::tap(int x, int y) {
	return x < Screen::w / 2 ? u"CURSOR-LEFT"_s : u"CURSOR-RIGHT"_s;
}

void BookDisplay::tick(InputHandler* input) {
	if (input->inputPressed(u"menu"_s) || input->inputPressed(u"exit"_s)) {
		Game::exitDisplay();
	} // Close the menu.
	if (input->inputPressed(u"cursor-left"_s)) {
		turnPage(-1);
	} // This is what turns the page back
	if (input->inputPressed(u"cursor-right"_s)) {
		turnPage(1);
	} // This is what turns the page forward
}

} // namespace minicraft
