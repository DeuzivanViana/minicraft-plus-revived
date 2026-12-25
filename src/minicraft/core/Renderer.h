#pragma once

#include "minicraft/core/Game.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Ellipsis;
class MinicraftImage;
class Screen;
class SignDisplayMenu;

class Guest;

class Renderer : public Game {
	friend class Guest; // Has its own picture
	Renderer();

public:
	static int HEIGHT;
	static int WIDTH;
	static float SCALE;
	static Screen* screen;             // Creates the main screen
	static SpriteLinker* spriteLinker; // The sprite linker for sprites

private:
	static platform::Image* image; // Creates an image to be displayed on the screen.
	static int topRightInset;      // The space at the top right that the touch buttons cover, in pixels of the game

public:
	static bool readyToRenderGameplay;
	static bool showDebugInfo;
	static SignDisplayMenu* signDisplayMenu;

private:
	static Ellipsis* ellipsis;
	static int potionRenderOffset;
	static SpriteLinker::LinkedSprite* hudSheet;

public:
	static MinicraftImage* loadDefaultSkinSheet();
	static void initScreen();

	/** Fits the game and the touch controls into the window. */
	static void resize();

	/**
	 * Renders the current screen. Called in game loop, a bit after tick().
	 */
	static void render();

	/** Chooses the image that is drawn on. It can be wider than the original game, but not higher. */
	static void setTarget(Screen* screen, platform::Image* image);
	static platform::Image* getImage() { return image; }
	/** The space that touch buttons cover at the top right of the view that is drawn, in pixels of the game. */
	static int getTopRightInset() { return topRightInset; }
	/**
	 * Draws everything that the player sees into the image, without showing it.
	 * @param left, right The parts at the sides that the status bars leave free
	 * @param topRight The space that the buttons cover at the top right
	 */
	static void drawView(int left, int right, int topRight);

private:
	static void renderLevel();

	/**
	 * Renders the main game GUI (hearts, Stamina bolts, name of the current item, etc.)
	 */
	static void renderHeldItem(int bar);
	static void renderGui();

public:
	static void renderBossbar(int length, String title);

private:
	static void renderQuestsDisplay();
	static void renderDebugInfo();

	/**
	 * Renders the "Click to focus" box when you click off the screen.
	 */
	static void renderFocusNagger();

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
