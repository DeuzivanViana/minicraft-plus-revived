#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/screen/Display.h"

namespace minicraft {

/** Covers the world with the squares of the level transition until the land around the player is generated. */
class ChunkWaitDisplay : public Display {
	static constexpr int DURATION = 20;
	/** The ticks since the land is ready. */
	int time = 0;
	SpriteLinker::LinkedSprite* hudSheet = nullptr;

public:
	ChunkWaitDisplay();
	/** Returns whether the player is in a place that is not generated yet. */
	static bool isNeeded();
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;
	bool coversWideScreen() override { return true; }
};

} // namespace minicraft
