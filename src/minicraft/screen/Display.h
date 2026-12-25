#pragma once

#include "platform/Window.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Menu;
class Screen;
class TouchAction;

/** What a finger or the mouse does on a display, in pixels of the game. A mouse also moves while no button is down. */
struct Pointer {
	platform::TouchPhase phase;
	int x, y;
	bool isMouse = false;
	bool isSecondButton = false; // The right one of a mouse
};

class Display : public Object {
	Display* parent = nullptr;

public:
	Array<Menu*> menus;
	int selection = 0;

private:
	bool canExit = false;
	bool clearScreen = false;

public:
	Display();
	explicit Display(Array<Menu*> menus);
	explicit Display(bool clearScreen);
	Display(bool clearScreen, Array<Menu*> menus);
	Display(bool clearScreen, bool canExit);
	Display(bool clearScreen, bool canExit, Array<Menu*> menus);

private:
	bool setParent = false;

public:
	/**
	 * Called during `Game#setDisplay`
	 */
	virtual void init(Display* parent);
	virtual void onExit();
	Display* getParent();
	virtual void tick(InputHandler* input);

protected:
	virtual void onSelectionChange(int oldSel, int newSel);

public:
	// Sub-classes can do extra rendering here; this renders each menu that should be rendered, in the order of the array, such that the currently selected menu is rendered last, so it appears on top (if they even overlap in the first place).
	virtual void render(Screen* screen);

	// The following are for touch screens. Places are in pixels of the game.

	/** The actions that have no button of their own on a touch screen. */
	virtual Array<TouchAction*> getTouchActions();
	/** Selects what is at a place. Returns the actions to press if it was already selected, or null. */
	virtual String tap(int x, int y);
	/**
	 * Whether the display gets the mouse, its wheel and all movements of a finger, instead of only `tap` and `scroll` from fingers.
	 * The menus of the game are only for keys, like in the Java version.
	 */
	virtual bool usesPointer() { return false; }
	virtual void pointer(const Pointer&) {}
	/** Moves the selection by a number of rows. */
	virtual void scroll(int rows);
	/** The height of the rows of `scroll`. */
	virtual int getTouchRowHeight();
	/** Whether the player can type text. */
	virtual bool isTyping();
	/** The part of the screen above this has to stay visible while the player types. */
	virtual int getTypingBottom();
	/** Whether the display also covers the parts of a wide screen that the PC version does not have. */
	virtual bool coversWideScreen();
	/**
	 * What the touch buttons act on. It is another object when what was pressed before must not act any more,
	 * and null if they have to act like in the game, without a menu.
	 */
	virtual Object* getTouchTarget() { return this; }
};

} // namespace minicraft
