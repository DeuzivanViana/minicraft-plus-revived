#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class TouchAction;
class Chest;
class InputHandler;
class Inventory;
class ItemHolder;
class MinicraftImage;
class OnScreenKeyboardMenu;
class Player;
class Screen;

class ContainerDisplay : public Display {
	static constexpr int padding = 10;
	MinicraftImage* counterSheet = nullptr;
	Player* player = nullptr;
	Chest* chest = nullptr;

public:
	ContainerDisplay(Player* player, Chest* chest);
	Chest* getChest() { return chest; }
	/** Moves one of a stack or everything, as far as there is space. Returns whether something may have changed. */
	static bool transfer(Inventory* from, int index, Inventory* to, bool all);
	OnScreenKeyboardMenu* onScreenKeyboardMenu = nullptr;
	void onSelectionChange(int oldSel, int newSel) override;

private:
	int getOtherIdx();

public:
	void render(Screen* screen) override;

private:
	// xp, yp - x, y target pixel; ys - y source pixel; w, h - w, h of a digit sprite; n - number to render
	void renderCounterNumber(Screen* screen, int xp, int yp, int ys, int w, int h, int n, int color);

	// Gives a percentage of heaviness according to size and capacity.
	// n <= cap && n >= 0 && cap > 0
	float calculateHeaviness(int n, int cap);

	// Constrain any possible floating point calculation error causing potential issues
	float constrainDecimal(float val);

	// Main color means more vibrant color, i.e. with greenness; else with whiteness instead
	// Colors here are calculated as two phases as of the property of RGB space.
	int colorByHeaviness(float val, bool main);

	/**
	 * Fading required color on counter background. Counter background here is hardcoded as #2A3299 while
	 * fading alpha (opacity) of the color is hardcoded as 35%.
	 */
	int fadeColor(int color);

public:
	void tick(InputHandler* input) override;
	Array<TouchAction*> getTouchActions() override;

	/** @deprecated This method is no longer in use by the removal of multiplayer system.
	 * Also, the game is paused when the display is shown, so it is not possible for the player to pickup items during this period. */
	void onInvUpdate(ItemHolder* holder);

private:
	void update();
};

} // namespace minicraft
