#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/touch/TouchControls.h"
#include "runtime/Runtime.h"

#include <vector>

namespace minicraft {

class Screen;

/** What a list, a grid or a row of tabs shows for one of its entries. */
class UiCell : public Object {
public:
	String icon = nullptr; // The name of an item
	String text = u""_s, value = u""_s; // The value is at the right side.
	int count = 1;      // Shown from 2
	int color = -1, valueColor = -1;
	double bar = -1;    // From 0 to 1, or less than 0 for none
	bool dim = false;
	bool mark = false; // With a line at the top
};

/** What the player did since the last tick. */
struct UiInput {
	int moveX = 0, moveY = 0; // The arrow keys
	int turn = 0;             // To the previous or next tab
	int scroll = 0;           // Rows
	bool confirm = false;
	bool tapped = false;
	int tapX = 0, tapY = 0;
	bool isSecondTap = false; // With the right button of a mouse
	bool hovers = false;      // A mouse moved to a new place.
	int pointerX = 0, pointerY = 0;
	String dragPart = nullptr; // From where something is dragged, or null
	int dragIndex = -1;
	bool dropped = false, dragsOne = false;
	bool isFinger = false; // It drags, so it covers what is below it.
	bool isHud = false;    // Nothing has the focus.
	String typed = u""_s; // With \b for each deleted character
	bool isTouch = false; // The hints of keys name what they do, but no keys.
};

/** What a screen remembers from one tick to the next: what is selected and typed, and where the parts were. */
class UiMemory : public Object {
public:
	class Place : public Object {
	public:
		String id;
		int index = -1; // Of a cell, or -1 for the whole part
		int x = 0, y = 0, width = 0, height = 0;
		bool focusable = false, isTabs = false, isField = false;
		bool canDrag = false, canDrop = false, scrolls = false;
		bool hovers = false; // A mouse selects it without a click.
		bool contains(int px, int py) { return px >= x && py >= y && px < x + width && py < y + height; }
	};
	class Window : public Object {
	public:
		int x, y, width, height;
		Window(int x, int y, int width, int height) : x(x), y(y), width(width), height(height) {}
	};

	HashMap<String, Integer>* numbers = new HashMap<String, Integer>();
	HashMap<String, String>* texts = new HashMap<String, String>();
	HashMap<String, Object*>* kept = new HashMap<String, Object*>();
	ArrayList<Place*>* places = new ArrayList<Place*>();
	Array<TouchAction*> touchActions = newArray<TouchAction*>(0);
	String focus = nullptr;
	int ticks = 0; // That it was described
	bool isTyping = false;
	int typingBottom = 0;
	Window* window = nullptr;  // What is outside of it is the world, or null if there is none
	String draggedIcon = nullptr; // To notice when another item is at the place

	int getNumber(String id, int fallback);
	/** Whether this part, that is new in this tick, has the focus. */
	bool has(String id) { return focus != nullptr && focus.equals(id); }
	/** What is at a place, or null. What is on top was added last. */
	Place* findPlace(int x, int y);
	/** Gives the focus to the part at a place, if it can have it. */
	void focusAt(int x, int y);
};

/**
 * The parts from which mods build their screens. A mod describes its screen anew in each tick: each part gets its place at once, answers what the
 * player did to it, and records what has to be drawn. So drawing never waits for a script.
 *
 * Touches and arrow keys use the places of the last tick, which are the ones that the player saw.
 */
class ModUi : public Object {
public:
	static constexpr int MAX_ELEMENTS = 3000, MAX_CELLS = 4000, MAX_COLUMNS = 8, CELL = 18, ROW = 10;
	/** The colors of parts that are not chosen by mods. */
	static constexpr int FILL = 0x100C46, FILL_SELECTED = 0x323CAA, LINE = 0x7882DC;

	struct TextOptions {
		int color = -1, valueColor = -1, startColor = -1;
		String icon = nullptr, value = u""_s;
		int start = 0; // How many of the first characters have `startColor`
		bool wrap = false, center = false, shadow = false;
		int maxLines = 20;
	};

	/** Where something was dragged from and to. */
	struct Drop {
		String from = nullptr, to = nullptr; // `to` is null if it was dropped outside of the window.
		int index = -1, toIndex = -1;
		bool one = false; // Only one of a stack
	};

private:
	class Element;
	struct Region {
		int x, y, width, bottom;
	};
	struct Columns {
		Region outer;
		std::vector<int> widths;
		size_t current;
		int top, lowest;
	};

	UiMemory* memory;
	UiInput input;
	String startFocus; // Where typed text goes
	Region region;
	std::vector<Columns> columns;
	ArrayList<Element*>* elements;
	ArrayList<UiMemory::Place*>* places = new ArrayList<UiMemory::Place*>();
	ArrayList<TouchAction*>* touchActions = new ArrayList<TouchAction*>();
	HashSet<String>* hiddenParts = nullptr;
	HashMap<String, Array<int>>* movedParts = nullptr;
	int hintX = 0, hintY = -1; // Where the next hint of a key goes
	String tappedId = nullptr;
	int tappedIndex = -1;
	bool tappedAgain = false; // What was tapped was already selected.
	bool secondTap = false;
	String activated = nullptr;
	UiCell* dragged = nullptr;
	UiMemory::Window* newWindow = nullptr;

	void add(Element* element);
	void addFill(int x, int y, int width, int height, int color, double opacity = 1);
	void addText(String text, int x, int y, int color);
	void addIcon(String item, int x, int y);
	void addFrame(int x, int y, int width, int height);
	void addPlace(String id, int index, int x, int y, int width, int height, bool focusable);
	/** Cuts a text to a width in pixels. */
	static String fit(String text, int width);
	/** Shows a cell of a grid or one with only an icon. */
	void addCell(UiCell* cell, int x, int y, bool selected);
	/** Makes the last place one from and to which items can be dragged, and shows it. */
	void addDrag(UiCell* cell, int x, int y);
	int select(String id, int count, int columnsOfGrid, int visibleRows, int& top);

public:
	const int width, height;

	ModUi(UiMemory* memory, const UiInput& input, int width, int height);

	// Places
	/** A frame like that of the menus. Hints of keys go to its bottom. */
	void window(String title, int x, int y, int width, int height);
	/** A darker area, or one of a color. */
	void panel(int x, int y, int width, int height, int color, double opacity);
	void at(int x, int y, int width, int height);
	/** Divides the width by weights. */
	void startColumns(const std::vector<double>& weights);
	void nextColumn();
	void endColumns();
	void space(int pixels);
	void separator();

	// What only shows something
	void text(String text, const TextOptions& options);
	void bar(double part, int color);
	void icon(String item);

	// What the player uses. Indexes start at 0, and are -1 if there is nothing to select.
	int tabs(String id, Array<UiCell*> names, int first);
	int grid(String id, Array<UiCell*> cells, int perRow, int rows, bool canDrag = false);
	/** One cell with a text next to it. */
	void slot(String id, UiCell* cell, String label);
	int list(String id, Array<UiCell*> cells, int rows);
	bool button(String id, String label, String icon);
	bool toggle(String id, String label, bool first);
	String field(String id, String hint, int maxLength);
	/** Shows a key and what it does. Returns whether the hint itself was tapped. */
	bool hint(String action, String key, String label, String heldAction);

	/** Whether the player confirmed the selected entry of a part in this tick. */
	bool isActivated(String id) { return activated != nullptr && activated.equals(id); }
	/** The cell of a part that was tapped or clicked in this tick, 0 for a part without cells, or -1. */
	int getTapped(String id, bool withSecondButton);
	/** What was dragged and let go in this tick. Returns false if there was nothing, or if it changed on the way. */
	bool getDrop(Drop& drop);
	/** Something that a script keeps until the screen closes. It is a number or a text, or null. */
	void remember(String name, Object* value);
	Object* recall(String name);
	int getTicks() { return memory->ticks; }
	bool isFocused(String id) { return memory->has(id); }
	/** Where the next hint of a key goes, if it is not the bottom of a window. */
	void placeHints(int x, int y) { hintX = x, hintY = y; }
	void setFocus(String id) { memory->focus = id; }
	void setText(String id, String text) { memory->texts->put(id, text); }
	void setSelected(String id, int index) { memory->numbers->put(id, Integer(index)); }
	bool isTyping() { return memory->isTyping; }
	int getMoveY() { return input.moveY; }
	bool isConfirmed() { return input.confirm; }

	// Only for the HUD
	void hidePart(String part);
	void movePart(String part, int x, int y);
	bool isHidden(String part) { return hiddenParts != nullptr && hiddenParts->contains(part); }
	/** How far a part of the HUD is moved, or null. */
	Array<int> getMove(String part) { return movedParts == nullptr ? Array<int>(nullptr) : movedParts->get(part); }

	/** Has to be called when the description is complete. */
	void finish();
	void render(Screen* screen);

	/** Whether the resources changed, so that the icons have to be found again. */
	static void forgetIcons();
};

} // namespace minicraft
