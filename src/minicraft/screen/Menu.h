#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Dimension;
class InputHandler;
class ListEntry;
class Point;
class Rectangle;
class RelPos;
class Screen;

class Menu : public Object {
public:
	class Builder;

private:
	static constexpr int LIMIT_TYPING_SEARCHER = 22;
	ArrayList<ListEntry*>* entries = nullptr;
	int spacing = 0;
	Rectangle* bounds = nullptr;
	Rectangle* entryBounds = nullptr;
	RelPos* entryPos =
		nullptr; // the x part of this is re-applied per entry, while the y part is calculated once using the cumulative height of all entries and spacing.
	String title = u""_s;
	int titleColor = 0;
	Point* titleLoc = nullptr; // standard point is anchor, with anchor.x + SpriteSheet.boxWidth
	bool drawVertically = false;
	bool hasFrame = false;
	bool selectable = false;

public:
	bool shouldRender_ = true;

private:
	int displayLength = 0;
	int padding = 0;
	bool wrap = false;

	// menu selection vars
	int selection = 0;
	int dispSelection = 0;
	int offset = 0;

	/**
	 * If there's searcher bar in menu
	 */
	bool useSearcherBar = false;
	bool searcherBarActive = false;
	List<Integer>* listSearcher = nullptr;
	int listPositionSearcher = 0;
	int selectionSearcher = 0;
	/**
	 * The actual typed word in searcher bar
	 */
	String typingSearcher;
	SpriteLinker::LinkedSprite* hudSheet = nullptr;
	Menu();

public:
	explicit Menu(Menu* m);
	void init();
	void setSelection(int idx);
	int getSelection();
	int getDispSelection();
	Array<ListEntry*> getEntries();
	void setEntries(Array<ListEntry*> entries);
	void setEntries(List<ListEntry*>* entries);
	ListEntry* getCurEntry();
	int getNumOptions();
	Rectangle* getBounds();
	String getTitle();
	bool isSelectable();
	bool shouldRender();
	bool isSearcherBarActive();
	/** The selectable entry at a place of the screen, or -1. */
	int getEntryAt(int x, int y);
	int getRowHeight();
	/** The bottom of the selected entry on the screen. */
	int getSelectionBottom();
	/** Moves the selection over the entries that are not selectable, and stops at the ends. */
	void moveSelection(int rows);

	/**
	 * @noinspection SameParameterValue
	 */
	void translate(int xoff, int yoff);
	virtual void tick(InputHandler* input);

private:
	/** The top of the first entry on the screen. */
	int getFirstRowTop();
	void doScroll();

public:
	virtual void render(Screen* screen);
	void updateSelectedEntry(ListEntry* newEntry);
	void updateEntry(int idx, ListEntry* newEntry);
	virtual void removeSelectedEntry();
	void setColors(Menu* model);

private:
	void renderFrame(Screen* screen);

public:
	// This needs to be in the Menu class, to have access to the private constructor and fields.
	class Builder : public Object {
		static Point* center;
		Menu* menu = nullptr;
		bool setSelectable_ = false;
		float padding = 1;
		RelPos* titlePos = nullptr;
		bool fullTitleColor = false;
		bool setTitleColor = false;
		int titleCol = 0;
		Point* anchor = nullptr;
		RelPos* menuPos = nullptr;
		Dimension* menuSize = nullptr;
		bool searcherBar = false;

	public:
		Builder(bool hasFrame, int entrySpacing, RelPos* entryPos, Array<ListEntry*> entries);
		Builder(bool hasFrame, int entrySpacing, RelPos* entryPos, List<ListEntry*>* entries);
		Menu::Builder* setEntries(Array<ListEntry*> entries);
		Menu::Builder* setEntries(List<ListEntry*>* entries);
		Menu::Builder* setPositioning(Point* anchor, RelPos* menuPos);
		Menu::Builder* setSize(int width, int height);
		Menu::Builder* setMenuSize(Dimension* d);
		Menu::Builder* setBounds(Rectangle* rect);
		Menu::Builder* setDisplayLength(int numEntries);
		Menu::Builder* setTitlePos(RelPos* rp);
		Menu::Builder* setTitle(String title);
		Menu::Builder* setTitle(String title, int color);
		Menu::Builder* setTitle(String title, int color, bool fullColor);
		Menu::Builder* setFrame(bool hasFrame);
		Menu::Builder* setScrollPolicies(float padding, bool wrap);
		Menu::Builder* setShouldRender(bool render);
		Menu::Builder* setSelectable(bool selectable);
		Menu::Builder* setSelection(int sel);
		Menu::Builder* setSelection(int sel, int dispSel);
		Menu::Builder* setSearcherBar(bool searcherBar);
		Menu* createMenu();

	private:
		Menu* createMenu(Menu::Builder* b);

	public:
		// returns a new Builder instance, that can be further modified to create another menu.
		Menu::Builder* copy();

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	String toString() override;
};

} // namespace minicraft
