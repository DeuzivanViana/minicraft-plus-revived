#pragma once

#include "dev/editor/Panel.h"

struct SDL_Texture;

namespace dev {

class MapPanel : public Panel {
	static constexpr int SIZE = 192; // The width and height of the shown area, in blocks

	SDL_Texture* texture = nullptr;
	int updates = 0; // The frames until the map is drawn again
	int left = 0, top = 0;

public:
	const char* getTitle() override { return "Map"; }
	Place getPlace() override { return RIGHT_BOTTOM; }
	void draw(SDL_Renderer* renderer) override;

private:
	void update(SDL_Renderer* renderer);
};

} // namespace dev
