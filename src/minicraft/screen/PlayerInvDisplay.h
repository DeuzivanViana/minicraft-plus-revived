#pragma once

#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class TouchAction;
class InputHandler;
class Inventory;
class MinicraftImage;
class OnScreenKeyboardMenu;
class Player;
class Screen;

class PlayerInvDisplay : public Display {
	static constexpr int padding = 10;
	Player* player = nullptr;
	MinicraftImage* counterSheet = nullptr;
	String itemDescription = u""_s;
	Menu::Builder* descriptionMenuBuilder = nullptr;
	bool creativeMode = false;
	Inventory* creativeInv = nullptr;

public:
	explicit PlayerInvDisplay(Player* player);

private:
	String getDescription();

public:
	OnScreenKeyboardMenu* onScreenKeyboardMenu = nullptr;
	void tick(InputHandler* input) override;
	Array<TouchAction*> getTouchActions() override;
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
	void onSelectionChange(int oldSel, int newSel) override;

private:
	int getOtherIdx();
	void update();
};

} // namespace minicraft
