#include "minicraft/screen/entry/ListEntry.h"

#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"

namespace minicraft {

int ListEntry::COL_UNSLCT = 0;
int ListEntry::COL_SLCT = 0;

void ListEntry::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Color::initClass();

	COL_UNSLCT = Color::GRAY;
	COL_SLCT = Color::WHITE;
}

void ListEntry::render(Screen* screen, int x, int y, bool isSelected, String contain, int containColor) {
	if (!visible) {
		return;
	}

	render(screen, x, y, isSelected);
	if (contain == nullptr || contain.isEmpty()) {
		return;
	}

	String string = toString();

	Font::drawColor(string.replace(contain, Color::toStringCode(containColor) + contain + Color::WHITE_CODE), screen, x, y);
}

void ListEntry::render(Screen* screen, int x, int y, bool isSelected) {
	if (visible) {
		String text = toString().replace(Color::WHITE_CODE + Color::GRAY_CODE, Color::toStringCode(getColor(isSelected)));
		if (text.contains(String::valueOf(Color::COLOR_CHAR))) {
			Font::drawColor(Color::toStringCode(getColor(isSelected)) + text, screen, x, y);
		} else {
			Font::draw(text, screen, x, y, getColor(isSelected));
		}
	}
}

int ListEntry::getColor(bool isSelected) {
	return isSelected ? COL_SLCT : COL_UNSLCT;
}

int ListEntry::getWidth() {
	return Font::textWidth(toString());
}

int ListEntry::getHeight() {
	return Font::textHeight();
}

bool ListEntry::isSelectable() {
	return selectable && visible;
}

bool ListEntry::isVisible() {
	return visible;
}

void ListEntry::setSelectable(bool selectable) {
	this->selectable = selectable;
}

void ListEntry::setVisible(bool visible) {
	this->visible = visible;
}

} // namespace minicraft
