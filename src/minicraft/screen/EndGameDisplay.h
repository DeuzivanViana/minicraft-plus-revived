#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;
class StringEntry;

class EndGameDisplay : public Display {
	static Random* random;
	static Array<String> scoredItems;
	int inputDelay = 0; // variable to delay the input of the player, so they won't skip the won menu by accident.
	int displayTimer = 0;
	int finalScore = 0;

public:
	EndGameDisplay();

private:
	void addBonus(String item);

public:
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;

private:
	Array<StringEntry*> getAndWriteUnlocks();

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
