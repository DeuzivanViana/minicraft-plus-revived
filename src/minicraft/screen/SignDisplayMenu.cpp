#include "minicraft/screen/SignDisplayMenu.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

SignDisplayMenu::SignDisplayMenu(Level* level, int x, int y)
	: Menu((new Menu::Builder(true, 0, RelPos::CENTER, Array<ListEntry*>()))
			  ->setPositioning(new Point(Screen::w / 2, 6), RelPos::BOTTOM)
			  ->setMenuSize(new Dimension(MinicraftImage::boxWidth * (SignDisplay::MAX_TEXT_LENGTH + 2),
				  MinicraftImage::boxWidth * (SignDisplay::MAX_ROW_COUNT + 2)))
			  ->setDisplayLength(4)
			  ->setSelectable(false)
			  ->createMenu()) {
	this->levelDepth = level->depth;
	this->x = x;
	this->y = y;
	List<String>* lines = nullptr;
	if ((lines = SignDisplay::getSign(levelDepth, x, y)) == nullptr) {
		lines = Collections::emptyList<String>();
		Logging::WORLDNAMED->warn(
			u"Sign at ({}, {}) does not exist or has not initialized, but a display menu is invoked."_s, Array<Object*> {box(x), box(y)});
	}
	setEntries(lines->stream()
			->map<ListEntry*>(lambda<Function<String, ListEntry*>>(
				[=, this](String r) -> ListEntry* { return cast<ListEntry>(new StringEntry(r, false)); }))
			->collect(Collectors::toList()));
}

bool SignDisplayMenu::differsFrom(int levelDepth, int x, int y) {
	return this->levelDepth != levelDepth || this->x != x || this->y != y;
}

bool SignDisplayMenu::matches(int levelDepth, int x, int y) {
	return this->levelDepth == levelDepth && this->x == x && this->y == y;
}

void SignDisplayMenu::tick(InputHandler* input) {}

} // namespace minicraft
