#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/tile/farming/CropTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Level;
class Screen;

class HeavenlyBerriesTile : public CropTile {
	Array<SpriteLinker::LinkedSprite*> spritStages;

public:
	explicit HeavenlyBerriesTile(String name);
	void render(Screen* screen, Level* level, int x, int y) override;
};

} // namespace minicraft
