#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/tile/farming/CropTile.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Level;
class Screen;

class TomatoTile : public CropTile {
	Array<SpriteLinker::LinkedSprite*> spritStages;

public:
	explicit TomatoTile(String name);
	void render(Screen* screen, Level* level, int x, int y) override;
};

} // namespace minicraft
