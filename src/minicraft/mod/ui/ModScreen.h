#pragma once

#include "minicraft/mod/ui/ModUi.h"
#include "minicraft/mod/ui/UiPointer.h"
#include "minicraft/screen/Display.h"

namespace minicraft {

class Chest;
class InputHandler;
class ModScripts;
class Player;
class Recipe;

/**
 * A screen that a script describes, once per tick. It can stand for a screen of the game, which opens instead when the script fails.
 * EXIT always closes it.
 */
class ModScreen : public Display {
	ModScripts* scripts;
	String script, function, argument;
	Display* original; // What it stands for, or null
	UiMemory* memory = new UiMemory();
	ModUi* ui = nullptr; // What is shown
	bool closing = false;
	InputHandler* currentInput = nullptr; // Only while the script runs
	bool wasTyping = false;
	ArrayList<Recipe*>* recipes = nullptr;
	int waitingScroll = 0, tapX = 0, tapY = 0;
	bool tapped = false;
	UiPointer uiPointer;

	UiInput readInput(InputHandler* input);
	void fail();

public:
	ModScreen(ModScripts* scripts, String script, String function, Display* original, String argument);

	void tick(InputHandler* input) override;
	void render(Screen* screen) override;
	Array<TouchAction*> getTouchActions() override;
	String tap(int x, int y) override;
	bool usesPointer() override { return true; }
	void pointer(const Pointer& pointer) override { uiPointer.add(pointer, memory); }
	void scroll(int rows) override;
	int getTouchRowHeight() override { return ModUi::CELL; }
	bool isTyping() override { return memory->isTyping; }
	int getTypingBottom() override { return memory->typingBottom; }

	void close() { closing = true; }
	/** Whether an action was pressed in this tick. Keys that write are not, while the player types. */
	bool isPressed(String action);
	bool isDown(String action);

	Display* getOriginal() { return original; }
	/** The chest that it shows, or null. */
	Chest* getChest();
	/** The recipes of the station that it shows, or those that need no station. */
	ArrayList<Recipe*>* getRecipes();
	UiMemory* getMemory() { return memory; }
};

} // namespace minicraft
