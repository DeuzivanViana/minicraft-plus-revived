#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;

class TitleDisplay : public Display {
	static Random* random;
	int rand = 0;
	int count = 0; // This and reverse are for the logo; they produce the fade-in/out effect.
	bool reverse = false;

public:
	TitleDisplay();
	void init(Display* parent) override;

private:
	void checkVersion();

public:
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;

private:
	static Array<String> splashes;

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
