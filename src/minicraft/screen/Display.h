#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Menu;
class Screen;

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
};

} // namespace minicraft
