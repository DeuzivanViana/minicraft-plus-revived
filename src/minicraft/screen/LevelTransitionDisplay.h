#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Screen;

class LevelTransitionDisplay : public Display {
	static constexpr int DURATION = 30;
	int dir = 0;  // Direction that you are changing levels. (going up or down stairs)
	int time = 0; // Time it spends on this menu
	bool waiting = false; // Whether the land of the new level is not generated yet
	SpriteLinker::LinkedSprite* hudSheet = nullptr;

public:
	explicit LevelTransitionDisplay(int dir);
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;
	bool coversWideScreen() override { return true; }
};

} // namespace minicraft
