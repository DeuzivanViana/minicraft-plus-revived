#include "minicraft/screen/Menu.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Insets.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

Menu::Menu() {
	entries = new ArrayList<ListEntry*>();
	entryPos = RelPos::CENTER;
	hudSheet = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);
}

Menu::Menu(Menu* m) {
	entries = new ArrayList<ListEntry*>();
	entryPos = RelPos::CENTER;
	hudSheet = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);
	entries->addAll(m->entries);
	spacing = m->spacing;
	bounds = m->bounds == nullptr ? (Rectangle*)nullptr : new Rectangle(m->bounds);
	entryBounds = m->entryBounds == nullptr ? (Rectangle*)nullptr : new Rectangle(m->entryBounds);
	entryPos = m->entryPos;
	title = m->title;
	titleColor = m->titleColor;
	titleLoc = m->titleLoc;
	drawVertically = m->drawVertically;
	hasFrame = m->hasFrame;
	selectable = m->selectable;
	shouldRender_ = m->shouldRender_;
	displayLength = m->displayLength;
	padding = m->padding;
	wrap = m->wrap;
	selection = m->selection;
	dispSelection = m->dispSelection;
	offset = m->offset;

	useSearcherBar = m->useSearcherBar;
	selectionSearcher = 0;
	listSearcher = new ArrayList<Integer>();
	listPositionSearcher = 0;
	typingSearcher = u""_s;
}

void Menu::init() {
	if (entries->size() == 0) {
		selection = 0;
		dispSelection = 0;
		offset = 0;
		return;
	}

	selection = Math::min(selection, entries->size() - 1);
	selection = Math::max(0, selection);

	if (!entries->get(selection)->isSelectable()) {
		int prevSel = selection;
		do {
			selection++;
			if (selection < 0) {
				selection = entries->size() - 1;
			}
			selection = modulo(selection, entries->size());
		} while (!entries->get(selection)->isSelectable() && selection != prevSel);
	}

	dispSelection = selection;
	dispSelection = Math::min(dispSelection, displayLength - 1);
	dispSelection = Math::max(0, dispSelection);

	doScroll();
}

void Menu::setSelection(int idx) {
	if (idx >= entries->size()) {
		idx = entries->size() - 1;
	}

	if (idx < 0) {
		idx = 0;
	}

	this->selection = idx;

	doScroll();
}

int Menu::getSelection() {
	return selection;
}

int Menu::getDispSelection() {
	return dispSelection;
}

Array<ListEntry*> Menu::getEntries() {
	return entries->toArray(newArray<ListEntry*>(0));
}

void Menu::setEntries(Array<ListEntry*> entries) {
	this->entries->clear();
	this->entries->addAll(0, Arrays::asList<ListEntry*>(entries));
}

void Menu::setEntries(List<ListEntry*>* entries) {
	this->entries->clear();
	this->entries->addAll(entries);
}

ListEntry* Menu::getCurEntry() {
	return entries->size() == 0 ? (ListEntry*)nullptr : entries->get(selection);
}

int Menu::getNumOptions() {
	return entries->size();
}

Rectangle* Menu::getBounds() {
	return new Rectangle(bounds);
}

String Menu::getTitle() {
	return title;
}

bool Menu::isSelectable() {
	return selectable;
}

bool Menu::shouldRender() {
	return shouldRender_;
}

bool Menu::isSearcherBarActive() {
	return searcherBarActive;
}

int Menu::getRowHeight() {
	return ListEntry::getHeight() + spacing;
}

int Menu::getFirstRowTop() {
	int y = entryBounds->getTop();
	if (wrap && entries->size() < displayLength) {
		int diff = displayLength - entries->size(); // we have to account for this many entry heights.
		int extra = diff * getRowHeight() / 2;
		y += extra;
	}
	return y;
}

int Menu::getSelectionBottom() {
	return getFirstRowTop() + (dispSelection + 1) * getRowHeight();
}

int Menu::getEntryAt(int x, int y) {
	int row = Math::floorDiv(y - getFirstRowTop() + spacing / 2, getRowHeight());
	if (x < bounds->getLeft() || x >= bounds->getRight() || row < 0 || row >= Math::min(displayLength, entries->size())) {
		return -1;
	}
	int index = wrap ? modulo(offset + row, entries->size()) : offset + row;
	return index < entries->size() && entries->get(index)->isSelectable() ? index : -1;
}

void Menu::moveSelection(int rows) {
	int step = rows < 0 ? -1 : 1;
	int target = selection;
	for (int i = selection + step; rows != 0 && i >= 0 && i < entries->size(); i += step) {
		if (entries->get(i)->isSelectable()) {
			target = i;
			rows -= step;
		}
	}
	if (target != selection) {
		Sound::play(u"select"_s);
		setSelection(target);
	}
}

void Menu::translate(int xoff, int yoff) {
	bounds->translate(xoff, yoff);
	entryBounds->translate(xoff, yoff);
	titleLoc->translate(xoff, yoff);
}

void Menu::tick(InputHandler* input) {
	if (!selectable || entries->size() == 0) {
		return;
	}

	int prevSel = selection;
	if (input->inputPressed(u"cursor-up"_s)) {
		selection--;
	}
	if (input->inputPressed(u"cursor-down"_s)) {
		selection++;
	}
	if (input->getMappedKey(u"shift+cursor-up"_s)->isClicked() && selectionSearcher == 0) {
		selectionSearcher -= 2;
	}
	if (input->getMappedKey(u"shift+cursor-down"_s)->isClicked() && selectionSearcher == 0) {
		selectionSearcher += 2;
	}
	if (prevSel != selection && selectionSearcher != 0) {
		selection = prevSel;
	}

	if (useSearcherBar) {
		if (input->getMappedKey(u"searcher-bar"_s)->isClicked()) {
			searcherBarActive = !searcherBarActive;
			input->addKeyTyped(u""_s, nullptr); // clear pressed key
		}

		if (!listSearcher->isEmpty() && selectionSearcher == 0) {
			int speed = input->getMappedKey(u"PAGE-UP"_s)->isClicked() ? -1 : input->getMappedKey(u"PAGE-DOWN"_s)->isClicked() ? 1 : 0;
			if (speed != 0) {
				int listPosition = listPositionSearcher + speed;
				if (listPosition < 0) {
					listPosition = listSearcher->size() - 1;
				}
				listPositionSearcher = modulo(listPosition, listSearcher->size());
				int position = listSearcher->get(listPositionSearcher);

				int difference = position - selection;
				selectionSearcher = difference > position ? -difference : difference;
			}
		}

		if (searcherBarActive) {
			String typingSearcher = input->addKeyTyped(this->typingSearcher, nullptr);
			input->maskInput(lambda<Predicate<String>>([=, this](String k) -> bool { return !k.equals(u"ENTER"_s); }));

			// check if word was updated
			if (typingSearcher.length() <= LIMIT_TYPING_SEARCHER && typingSearcher.length() != this->typingSearcher.length()) {
				this->typingSearcher = typingSearcher;
				listSearcher->clear();
				listPositionSearcher = 0;

				Iterator<ListEntry*>* entryIt = entries->iterator();
				bool shouldSelect = true;
				for (int i = 0; entryIt->hasNext(); i++) {
					ListEntry* entry = entryIt->next();

					String stringEntry = entry->toString().toLowerCase(Locale::ENGLISH);
					String typingString = typingSearcher.toLowerCase(Locale::ENGLISH);

					if (stringEntry.contains(typingString)) {
						if (shouldSelect) {
							int difference = i - selection;
							selectionSearcher = difference > i ? -difference : difference;

							shouldSelect = false;
						}

						listSearcher->add(Integer(i));
					}
				}
			}
		}

		if (selectionSearcher != 0) {
			bool downDirection = selectionSearcher > 0;
			selectionSearcher += downDirection ? -1 : 1;
			selection += downDirection ? 1 : -1;
		}
	}

	int delta = selection - prevSel;
	selection = prevSel;
	if (delta == 0) {
		entries->get(selection)->tick(input); // only ticks the entry on a frame where the selection cursor has not moved.
		return;
	} else {
		Sound::play(u"select"_s);
	}

	do {
		selection += delta;
		if (selection < 0) {
			selection = entries->size() - 1;
		}
		selection = modulo(selection, entries->size());
	} while (!entries->get(selection)->isSelectable() && selection != prevSel);

	// update offset and selection displayed
	dispSelection += selection - prevSel;

	if (dispSelection < 0) {
		dispSelection = 0;
	}
	if (dispSelection >= displayLength) {
		dispSelection = displayLength - 1;
	}

	doScroll();
}

void Menu::doScroll() {
	// check if dispSelection is past padding point, and if so, bring it back in

	dispSelection = selection - this->offset;
	int offset = this->offset;

	// for scrolling up
	while ((dispSelection < padding || (!wrap && offset + displayLength > entries->size())) && (wrap || offset > 0)) {
		offset--;
		dispSelection++;
	}

	// for scrolling down
	while ((displayLength - dispSelection <= padding || (!wrap && offset < 0)) && (wrap || offset + displayLength < entries->size())) {
		offset++;
		dispSelection--;
	}

	// only useful when wrap is true
	if (offset < 0) {
		offset += entries->size();
	}
	if (offset > 0) {
		offset = modulo(offset, entries->size());
	}

	this->offset = offset;
}

void Menu::render(Screen* screen) {
	renderFrame(screen);

	// render the title
	if (title.length() > 0) {
		if (drawVertically) {
			for (int i = 0; i < title.length(); i++) {
				if (hasFrame) {
					screen->render(titleLoc->x, titleLoc->y + i * Font::textHeight(), 3, 6, 0, hudSheet->getSheet());
				}
				Font::draw(title.substring(i, i + 1), screen, titleLoc->x, titleLoc->y + i * Font::textHeight(), titleColor);
			}
		} else {
			for (int i = 0; i < title.length(); i++) {
				if (hasFrame) {
					screen->render(titleLoc->x + i * Font::textWidth(u" "_s), titleLoc->y, 3, 6, 0, hudSheet->getSheet());
				}
				Font::draw(title.substring(i, i + 1), screen, titleLoc->x + i * Font::textWidth(u" "_s), titleLoc->y, titleColor);
			}
		}
	}

	// render searcher bar
	if (searcherBarActive && useSearcherBar) {
		int spaceWidth = Font::textWidth(u" "_s);
		int leading = typingSearcher.length() * spaceWidth / 2;
		// int xSearcherBar = titleLoc.x + title.length() * spaceWidth / 3 - title.length() / 2;
		int xSearcherBar = titleLoc->x + title.length() * 8 / 2 - 16;

		if (xSearcherBar - leading < 0) {
			leading += xSearcherBar - leading;
		}

		for (int i = 0; i < typingSearcher.length() + 4; i++) {
			if (hasFrame) {
				screen->render(xSearcherBar + spaceWidth * i - leading, titleLoc->y - 8, 3, 6, 0, hudSheet->getSheet());
			}

			Font::draw(u"> "_s + typingSearcher + u" <"_s, screen, xSearcherBar - leading, titleLoc->y - 8,
				typingSearcher.length() < LIMIT_TYPING_SEARCHER ? Color::YELLOW : Color::RED);
		}
	}

	// render the options
	int y = getFirstRowTop();
	bool special = wrap && entries->size() < displayLength;
	for (int i = offset; i < (wrap ? offset + displayLength : Math::min(offset + displayLength, entries->size())); i++) {
		if (special && i - offset >= entries->size()) {
			break;
		}

		int idx = modulo(i, entries->size());
		ListEntry* entry = entries->get(idx);

		if (!(instanceOf<BlankEntry>(entry))) {
			Point* pos = entryPos->positionRect(new Dimension(entry->getWidth(), ListEntry::getHeight()),
				new Rectangle(entryBounds->getLeft(), y, entryBounds->getWidth(), ListEntry::getHeight(), Rectangle::CORNER_DIMS));
			bool selected = idx == selection;
			if (searcherBarActive && useSearcherBar) {
				entry->render(screen, pos->x, pos->y, selected, typingSearcher, Color::YELLOW);
			} else {
				entry->render(screen, pos->x, pos->y, selected);
			}
			if (selected && entry->isSelectable()) {
				// draw the arrows
				Font::draw(u"> "_s, screen, pos->x - Font::textWidth(u"> "_s), y, ListEntry::COL_SLCT);
				Font::draw(u" <"_s, screen, pos->x + entry->getWidth(), y, ListEntry::COL_SLCT);
			}
		}

		y += ListEntry::getHeight() + spacing;
	}
}

void Menu::updateSelectedEntry(ListEntry* newEntry) {
	updateEntry(selection, newEntry);
}

void Menu::updateEntry(int idx, ListEntry* newEntry) {
	if (idx >= 0 && idx < entries->size()) {
		entries->set(idx, newEntry);
	}
}

void Menu::removeSelectedEntry() {
	entries->remove(selection);

	if (selection >= entries->size()) {
		selection = entries->size() - 1;
	}
	if (selection < 0) {
		selection = 0;
	}

	doScroll();
}

void Menu::setColors(Menu* model) {
	titleColor = model->titleColor;
}

void Menu::renderFrame(Screen* screen) {
	if (!hasFrame) {
		return;
	}

	int bottom = bounds->getBottom() - MinicraftImage::boxWidth;
	int right = bounds->getRight() - MinicraftImage::boxWidth;

	for (int y = bounds->getTop(); y <= bottom; y += MinicraftImage::boxWidth) {     // loop through the height of the bounds
		for (int x = bounds->getLeft(); x <= right; x += MinicraftImage::boxWidth) { // loop through the width of the bounds

			bool xend = x == bounds->getLeft() || x == right;
			bool yend = y == bounds->getTop() || y == bottom;
			int spriteoffset = (xend && yend ? 0 : (yend ? 1 : (xend ? 2 : 3))); // determines which sprite to use
			int mirrors = (x == right ? 1 : 0) + (y == bottom ? 2 : 0);          // gets mirroring

			screen->render(x, y, spriteoffset, 6, mirrors, hudSheet->getSheet());

			if (x < right && x + MinicraftImage::boxWidth > right) {
				x = right - MinicraftImage::boxWidth;
			}
		}

		if (y < bottom && y + MinicraftImage::boxWidth > bottom) {
			y = bottom - MinicraftImage::boxWidth;
		}
	}
}

String Menu::toString() {
	return title + u"-Menu["_s + bounds + u"]"_s;
}

Point* Menu::Builder::center = nullptr;

void Menu::Builder::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Screen::initClass();

	center = new Point(Screen::w / 2, Screen::h / 2);
}

Menu::Builder::Builder(bool hasFrame, int entrySpacing, RelPos* entryPos, Array<ListEntry*> entries)
	: Builder(hasFrame, entrySpacing, entryPos, Arrays::asList<ListEntry*>(entries)) {}

Menu::Builder::Builder(bool hasFrame, int entrySpacing, RelPos* entryPos, List<ListEntry*>* entries) {
	titlePos = RelPos::TOP;
	titleCol = Color::YELLOW;
	anchor = center;
	menuPos = RelPos::CENTER;
	menu = new Menu();
	setEntries(entries);
	menu->hasFrame = hasFrame;
	menu->spacing = entrySpacing;
	menu->entryPos = entryPos;
}

Menu::Builder* Menu::Builder::setEntries(Array<ListEntry*> entries) {
	return setEntries(Arrays::asList<ListEntry*>(entries));
}

Menu::Builder* Menu::Builder::setEntries(List<ListEntry*>* entries) {
	menu->entries->clear();
	menu->entries->addAll(entries);
	return this;
}

Menu::Builder* Menu::Builder::setPositioning(Point* anchor, RelPos* menuPos) {
	this->anchor = anchor == nullptr ? new Point() : anchor;
	this->menuPos = menuPos == nullptr ? RelPos::BOTTOM_RIGHT : menuPos;
	return this;
}

Menu::Builder* Menu::Builder::setSize(int width, int height) {
	menuSize = new Dimension(width, height);
	return this;
}

Menu::Builder* Menu::Builder::setMenuSize(Dimension* d) {
	menuSize = d;
	return this;
}

Menu::Builder* Menu::Builder::setBounds(Rectangle* rect) {
	menuSize = rect->getSize();
	setPositioning(rect->getCenter(), RelPos::CENTER); // because the anchor represents the center of the rectangle.
	return this;
}

Menu::Builder* Menu::Builder::setDisplayLength(int numEntries) {
	menu->displayLength = numEntries;
	return this;
}

Menu::Builder* Menu::Builder::setTitlePos(RelPos* rp) {
	titlePos = (rp == nullptr ? RelPos::TOP : rp);
	return this;
}

Menu::Builder* Menu::Builder::setTitle(String title) {
	menu->title = title;
	return this;
}

Menu::Builder* Menu::Builder::setTitle(String title, int color) {
	return setTitle(title, color, false);
}

Menu::Builder* Menu::Builder::setTitle(String title, int color, bool fullColor) {
	menu->title = title;

	fullTitleColor = fullColor;
	setTitleColor = true;
	if (fullColor) {
		// this means that the color is the full 4 parts, abcd. Otherwise, it is assumed it is only the main component, the one that matters.
		menu->titleColor = color;
	} else {
		titleCol = color;
	}

	return this;
}

Menu::Builder* Menu::Builder::setFrame(bool hasFrame) {
	menu->hasFrame = hasFrame;
	return this;
}

Menu::Builder* Menu::Builder::setScrollPolicies(float padding, bool wrap) {
	this->padding = padding;
	menu->wrap = wrap;
	return this;
}

Menu::Builder* Menu::Builder::setShouldRender(bool render) {
	menu->shouldRender_ = render;
	return this;
}

Menu::Builder* Menu::Builder::setSelectable(bool selectable) {
	setSelectable_ = true;
	menu->selectable = selectable;
	return this;
}

Menu::Builder* Menu::Builder::setSelection(int sel) {
	menu->selection = sel;
	return this;
}

Menu::Builder* Menu::Builder::setSelection(int sel, int dispSel) {
	menu->selection = sel;
	menu->dispSelection = dispSel;
	return this;
}

Menu::Builder* Menu::Builder::setSearcherBar(bool searcherBar) {
	this->searcherBar = searcherBar;

	return this;
}

Menu* Menu::Builder::createMenu() {
	// this way, I don't have to reference all the variables to a different var.
	return copy()->createMenu(this);
}

Menu* Menu::Builder::createMenu(Menu::Builder* b) {
	if (b == this) {
		return copy()->createMenu(this);
	}

	menu->title = Localization::getLocalized(menu->title, Array<Object*>());

	// set default selectability
	if (!setSelectable_) {
		for (ListEntry* entry : *menu->entries) {
			menu->selectable = menu->selectable || entry->isSelectable();
			if (menu->selectable) {
				break;
			}
		}
	}

	// check the centering of the title, and find the dimensions of the title's display space.

	menu->drawVertically = titlePos == RelPos::LEFT || titlePos == RelPos::RIGHT;

	Dimension* titleDim = menu->drawVertically ? new Dimension(Font::textHeight() * 2, Font::textWidth(menu->title))
											   : new Dimension(Font::textWidth(menu->title), Font::textHeight() * 2);

	// find the area used by the title and/or frame, that can't be used by the entries

	/* Create an Insets instance, and do the following...
	 * - if the menu is selectable, add 2 buffer spaces on the left and right, for the selection arrows.
	 * - if the menu has a frame, then add one buffer space to all 4 sides
	 * - if the menu has a title AND a frame, do nothing.
	 * - if the menu has a title and NO frame, add two spaces to whatever side the title is on
	 *
	 * Remember to set the title pos one space inside the left/right bounds, so it doesn't touch the frame corner.
	 *
	 * Starting with the entry size figured out, add the insets to get the total size.
	 * Starting with the menu size set, subtract the insets to get the entry size.
	 */

	Insets* border = nullptr;
	if (menu->hasFrame) {
		border = new Insets(MinicraftImage::boxWidth);
	} else {
		// add frame insets

		border = new Insets();

		// add title insets
		if (menu->title.length() > 0 && titlePos != RelPos::CENTER) {
			RelPos* c = titlePos;
			int space = MinicraftImage::boxWidth * 2;
			if (c->yIndex == 0) {
				border->top = space;
			} else if (c->yIndex == 2) {
				border->bottom = space;
			} else if (c->xIndex == 0) {
				// must be center left
				border->left = space;
			} else if (c->xIndex == 2) {
				// must be center right
				border->right = space;
			}
		}
	}

	if (menu->isSelectable()) {
		// add spacing for selection cursors
		border->left += MinicraftImage::boxWidth * 2;
		border->right += MinicraftImage::boxWidth * 2;
	}

	if (menu->wrap && menu->displayLength > 0) {
		menu->displayLength = Math::min(menu->displayLength, menu->entries->size());
	}

	// I have anchor and menu's relative position to it, and may or may not have size.
	Dimension* entrySize = nullptr;

	if (menuSize == nullptr) {
		int width = titleDim->width;
		for (ListEntry* entry : *menu->entries) {
			int entryWidth = entry->getWidth();
			if (menu->isSelectable() && !entry->isSelectable()) {
				entryWidth = Math::max(0, entryWidth - MinicraftImage::boxWidth * 4);
			}
			width = Math::max(width, entryWidth);
		}

		if (menu->displayLength > 0) { // has been set; use to determine entry bounds
			int height = (ListEntry::getHeight() + menu->spacing) * menu->displayLength - menu->spacing;

			entrySize = new Dimension(width, height);
		} else {
			// no set size; just keep going to the edges of the screen

			int maxHeight = 0;
			if (menuPos->yIndex == 0) {
				// anchor is lowest down coordinate (highest y value)
				maxHeight = anchor->y;
			} else if (menuPos->yIndex == 2) {
				maxHeight = Screen::h - anchor->y;
			} else {
				// is centered; take the lowest value of the other two, and double it
				maxHeight = Math::min(anchor->y, Screen::h - anchor->y) * 2;
			}

			maxHeight -= border->top + border->bottom; // reserve border space

			int entryHeight = menu->spacing + ListEntry::getHeight();
			int totalHeight = entryHeight * menu->entries->size() - menu->spacing;
			maxHeight = (divide(maxHeight + menu->spacing, entryHeight)) * entryHeight - menu->spacing;

			entrySize = new Dimension(width, Math::min(maxHeight, totalHeight));
		}

		menuSize = border->addTo(entrySize);
	} else {
		// menuSize was set manually
		entrySize = border->subtractFrom(menuSize);
	}

	// set default max display length (needs size first)
	if (menu->displayLength <= 0 && menu->entries->size() > 0) {
		menu->displayLength = divide(entrySize->height + menu->spacing, ListEntry::getHeight() + menu->spacing);
	}

	// based on the menu centering, and the anchor, determine the upper-left point from which to draw the menu.
	menu->bounds = menuPos->positionRect(menuSize, anchor, new Rectangle()); // reset to a value that is actually useful to the menu

	menu->entryBounds = border->subtractFrom(menu->bounds);

	menu->titleLoc = titlePos->positionRect(titleDim, menu->bounds);

	if (titlePos->xIndex == 0 && titlePos->yIndex != 1) {
		menu->titleLoc->x += MinicraftImage::boxWidth;
	}
	if (titlePos->xIndex == 2 && titlePos->yIndex != 1) {
		menu->titleLoc->x -= MinicraftImage::boxWidth;
	}

	// set the menu title color
	if (menu->title.length() > 0) {
		if (fullTitleColor) {
			menu->titleColor = titleCol;
		} else {
			if (!setTitleColor) {
				titleCol = menu->hasFrame ? Color::YELLOW : Color::WHITE;
			}
			menu->titleColor = titleCol; // make it match the frame color, or be transparent
		}
	}

	if (padding < 0) {
		padding = 0;
	}
	if (padding > 1) {
		padding = 1;
	}
	menu->padding = toInt(Math::floor(padding * menu->displayLength / 2));

	menu->useSearcherBar = searcherBar;

	// done setting defaults/values; return the new menu

	menu->init(); // any setup the menu does by itself right before being finished.
	return menu;
}

Menu::Builder* Menu::Builder::copy() {
	Menu::Builder* b = new Menu::Builder(menu->hasFrame, menu->spacing, menu->entryPos, menu->entries);

	b->menu = new Menu(menu);

	b->anchor = anchor == nullptr ? (Point*)nullptr : new Point(anchor);
	b->menuSize = menuSize == nullptr ? (Dimension*)nullptr : new Dimension(menuSize);
	b->menuPos = menuPos;
	b->setSelectable_ = setSelectable_;
	b->padding = padding;
	b->titlePos = titlePos;
	b->fullTitleColor = fullTitleColor;
	b->setTitleColor = setTitleColor;
	b->titleCol = titleCol;
	b->searcherBar = searcherBar;

	return b;
}

} // namespace minicraft
