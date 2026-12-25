#include "minicraft/touch/TouchLayout.h"

#include <algorithm>
#include <cmath>

namespace minicraft {

// Sizes on the grid
constexpr int PAD = 63, MAIN = 34, SMALL = 28, GAP = 2;
constexpr int DROP_WIDTH = 58, PAUSE_WIDTH = 28, BAR_HEIGHT = 16;
constexpr int GROUP = 66;       // The height of the buttons around the main one
constexpr int BOTTOM_SPACE = 30; // Keeps the status bars visible in full screen, and the thumbs away from the corner
constexpr int DEFAULT_MARGIN = 2;
constexpr int MAX_VERTICAL_MARGIN = 4; // For the arrangement of a mod

/** The buttons of one side never take more than this part of the width with a small margin. */
constexpr float MAX_PANEL = 0.21f;

TouchLayout::TouchLayout(int windowWidth, int windowHeight, Mode mode, int margin, Insets cutouts, bool showButtons, const Arrangement* arrangement)
	: mode(mode), windowWidth(windowWidth), windowHeight(windowHeight) {
	unit = std::max(0.01f, std::min(windowHeight / static_cast<float>(GAME_HEIGHT), windowWidth * MAX_PANEL / (PANEL + DEFAULT_MARGIN)));
	gridWidth = std::max(1, static_cast<int>(windowWidth / unit));
	gridHeight = std::max(1, static_cast<int>(windowHeight / unit));

	const int left = static_cast<int>(std::ceil(cutouts.left / unit)) + margin;
	const int right = gridWidth - static_cast<int>(std::ceil(cutouts.right / unit)) - margin;
	const int top = static_cast<int>(std::ceil(cutouts.top / unit)) + margin;
	const int bottom = gridHeight - static_cast<int>(std::ceil(cutouts.bottom / unit)) - margin;
	const int group = std::max(top + BAR_HEIGHT + GAP, bottom - BOTTOM_SPACE - GROUP);

	buttons[Pad] = {left, group, PAD, PAD};
	buttons[Pause] = {left, top, PAUSE_WIDTH, BAR_HEIGHT};
	buttons[Drop] = {right - DROP_WIDTH, top, DROP_WIDTH, BAR_HEIGHT};
	buttons[Main] = {right - MAIN, group + GROUP - MAIN, MAIN, MAIN};
	buttons[Craft] = {right - SMALL, group, SMALL, SMALL};
	buttons[Menu] = {right - MAIN - GAP - SMALL, group + GROUP - SMALL + 4, SMALL, SMALL};
	buttons[Pickup] = {right - MAIN - GAP - SMALL, group + 8, SMALL, SMALL};

	actions = buttons[Drop];
	if (arrangement != nullptr) {
		// The distance from the sides is for the hands and for cameras. The space from the top to the bottom is too small for it.
		place(*arrangement, left, top - std::max(0, margin - MAX_VERTICAL_MARGIN), right, bottom + std::max(0, margin - MAX_VERTICAL_MARGIN));
	}

	if (mode == FullScreen) {
		gameWidth = std::max(GAME_WIDTH, static_cast<int>(std::lround(GAME_HEIGHT * static_cast<float>(windowWidth) / windowHeight)));
		const float scale = std::min(windowWidth / static_cast<float>(gameWidth), windowHeight / static_cast<float>(GAME_HEIGHT));
		game.width = std::min(windowWidth, static_cast<int>(std::lround(gameWidth * scale)));
		game.height = std::min(windowHeight, static_cast<int>(std::lround(GAME_HEIGHT * scale)));
		if (windowWidth - game.width <= scale) game.width = windowWidth; // Only a part of a pixel is missing.
		if (windowHeight - game.height <= scale) game.height = windowHeight;
		game.x = (windowWidth - game.width) / 2;
		game.y = (windowHeight - game.height) / 2;
		insets = {static_cast<int>(std::ceil(cutouts.left / scale)), 0, static_cast<int>(std::ceil(cutouts.right / scale)), 0};
		return;
	}

	int areaLeft = cutouts.left, areaRight = windowWidth - cutouts.right;
	if (showButtons) {
		areaLeft = static_cast<int>(std::ceil((left + PANEL + 1) * unit));
		areaRight = static_cast<int>((right - PANEL - 1) * unit);
	}
	const int areaWidth = std::max(1, areaRight - areaLeft);
	const float scale = std::min(areaWidth / static_cast<float>(GAME_WIDTH), windowHeight / static_cast<float>(GAME_HEIGHT));
	game.width = static_cast<int>(GAME_WIDTH * scale);
	game.height = static_cast<int>(GAME_HEIGHT * scale + 0.01f);
	game.y = (windowHeight - game.height) / 2;
	// In the middle of the window if possible, because the camera only takes space on one side.
	game.x = std::clamp((windowWidth - game.width) / 2, areaLeft, std::max(areaLeft, areaRight - game.width));
}

void TouchLayout::place(const Arrangement& arrangement, int left, int top, int right, int bottom) {
	auto toRect = [&](const Placement& place) {
		const bool isLeft = place.corner == Placement::TopLeft || place.corner == Placement::BottomLeft;
		const bool isTop = place.corner == Placement::TopLeft || place.corner == Placement::TopRight;
		return Rect {isLeft ? left + place.x : right - place.x - place.width, isTop ? top + place.y : bottom - place.y - place.height, place.width, place.height};
	};
	for (size_t i = 0; i < buttons.size(); i++) {
		buttons[i] = toRect(arrangement.buttons[i]);
		round[i] = arrangement.buttons[i].isRound;
	}
	for (const Placement& extra : arrangement.extras) {
		extras.push_back(toRect(extra));
		roundExtras.push_back(extra.isRound);
	}
	actions = toRect(arrangement.actions);
	stick = arrangement.isStick;
}

TouchLayout::Rect TouchLayout::toWindow(Rect grid) const {
	const int x = static_cast<int>(grid.x * unit), y = static_cast<int>(grid.y * unit);
	return {x, y, static_cast<int>((grid.x + grid.width) * unit) - x, static_cast<int>((grid.y + grid.height) * unit) - y};
}

int TouchLayout::getTopRightInset() const {
	if (mode != FullScreen) return 0;
	int left = actions.x;
	for (const Rect& button : buttons) { // Those that share the height of the texts
		if (button.x > gridWidth / 2 && button.y < gridHeight / 4) left = std::min(left, button.x);
	}
	return static_cast<int>(std::ceil((windowWidth - left * unit) * gameWidth / game.width));
}

TouchLayout::Rect TouchLayout::getAction(int line) const {
	Rect area = actions;
	area.y += line * (area.height + GAP);
	return area;
}

} // namespace minicraft
