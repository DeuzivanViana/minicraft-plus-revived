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

class Renderer : public Game {
	Renderer();

public:
	static int HEIGHT;
	static int WIDTH;
	static float SCALE;
	static Screen* screen;             // Creates the main screen
	static SpriteLinker* spriteLinker; // The sprite linker for sprites

private:
	static platform::Image* image; // Creates an image to be displayed on the screen.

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

private:
	static void renderLevel();

	/**
	 * Renders the main game GUI (hearts, Stamina bolts, name of the current item, etc.)
	 */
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
