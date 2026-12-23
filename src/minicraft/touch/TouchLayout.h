#pragma once

#include <array>

namespace minicraft {

/**
 * Where the game and the touch buttons are on the screen of a phone.
 * This is only geometry. The buttons are placed on a grid of large pixels, which has the height of the game when there is enough space.
 */
class TouchLayout {
public:
	/** In the order of the setting. */
	enum Mode { SidePanels, FullScreen };
	enum Button { Pad, Main, Menu, Craft, Pickup, Drop, Pause, BUTTON_COUNT };

	struct Rect {
		int x = 0, y = 0, width = 0, height = 0;
		bool contains(float px, float py) const { return px >= x && py >= y && px < x + width && py < y + height; }
	};
	/** The parts of each side of the window that a camera covers. */
	struct Insets {
		int left = 0, top = 0, right = 0, bottom = 0;
	};

	/** The size of the original game. */
	static constexpr int GAME_WIDTH = 288, GAME_HEIGHT = 192;
	/** The number of lines for the actions of a menu, which are below each other at the top right. */
	static constexpr int MAX_ACTIONS = 4;

private:
	Mode mode;
	int windowWidth, windowHeight;
	Insets insets; // On the grid, zero in the side panels, where the game is never below the camera
	float unit;    // The size of a pixel of the grid
	int gridWidth, gridHeight;
	int gameWidth = GAME_WIDTH;
	Rect game;
	std::array<Rect, BUTTON_COUNT> buttons;

	Rect toWindow(Rect grid) const;

public:
	/** @param margin The distance between the buttons and the sides of the window, on the grid */
	TouchLayout(int windowWidth, int windowHeight, Mode mode, int margin, Insets cutouts, bool showButtons);

	/** The part of the window that shows the game, in pixels of the window. */
	Rect getGameArea() const { return game; }
	/** How much of the world is visible, in pixels of the game. */
	int getGameWidth() const { return gameWidth; }
	bool isFullScreen() const { return mode == FullScreen; }
	/** The parts of the game that a camera covers, in pixels of the game. */
	Insets getGameInsets() const { return insets; }
	/** The space that the buttons at the top right take from the game, in pixels of the game. */
	int getTopRightInset() const;

	int getGridWidth() const { return gridWidth; }
	int getGridHeight() const { return gridHeight; }
	float toGridX(float x) const { return x / unit; }
	float toGridY(float y) const { return y / unit; }
	/** The place of a button on the grid. */
	Rect getButton(Button button) const { return buttons[button]; }
	/** The place of a button in pixels of the window. */
	Rect getButtonArea(Button button) const { return toWindow(buttons[button]); }
	/** The place of a line of the actions of a menu, on the grid. */
	Rect getAction(int line) const;
};

} // namespace minicraft
