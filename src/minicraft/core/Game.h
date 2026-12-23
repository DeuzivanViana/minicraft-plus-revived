#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Display;
class InputHandler;
class Level;
class Player;
class Version;

class Game : public Object {
public:
	Game();
	static constexpr String NAME = u"Minicraft Plus"_s; // This is the name on the application window.
	static Version* VERSION;
	static InputHandler* input; // Input used in Game, Player, and just about all the *Menu classes.
	static Player* player;
	static List<String>* notifications;
	static int MAX_FPS;

	// DISPLAY
	static Display* currentDisplay;
	static ArrayDeque<Display*>* displayQuery;
	static void setDisplay(Display* display);
	static void exitDisplay();
	static void exitDisplay(int depth);
	static Display* getDisplay();

	// GAMEMODE
	static bool isMode(String mode);

	// LEVEL
	static Array<Level*> levels; // This array stores the different levels.
	static int currentLevel;     // This is the level the player is on. It defaults to 3, the surface.

	// GAME
	static String gameDir; // The directory in which all the game files are stored
	static bool gameOver;  // If the player wins this is set to true.
	static bool running;
	static void quit();
	/** Loads everything the game needs and creates its window, which stays hidden. */
	static void load(Array<String> args);
	static void main(Array<String> args);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
