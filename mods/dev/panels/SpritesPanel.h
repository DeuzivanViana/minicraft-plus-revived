#pragma once

#include "dev/editor/Panel.h"

struct SDL_Texture;

namespace minicraft {
class MinicraftImage;
}

namespace dev {

class SpritesPanel : public Panel {
	int type = 0;     // The ordinal of a `SpriteType`
	int selected = 0; // The position in the sorted list of sheets
	float zoom = 2;
	SDL_Texture* texture = nullptr;
	minicraft::MinicraftImage* shown = nullptr; // The sheet that the texture contains

public:
	const char* getTitle() override { return "Sprites"; }
	Place getPlace() override { return BOTTOM; }
	bool needsWorld() override { return false; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev
