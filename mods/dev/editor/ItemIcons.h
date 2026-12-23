#pragma once

#include "dev/Runtime.h"

struct SDL_Renderer;
struct SDL_Texture;

namespace minicraft {
class Item;
}

namespace dev {

/** Draws the sprites of the items in the menu. */
class ItemIcons : public Object {
	static constexpr int SIZE = 8; // Of a sprite, in pixels
	static constexpr int COLUMNS = 32;

	SDL_Texture* texture = nullptr;
	int rows = 0;

public:
	/** Copies the sprites of the items to a texture. Must be repeated when the resource pack changes. */
	void load(SDL_Renderer* renderer, ArrayList<minicraft::Item*>* items);
	/** Draws the icon of an item, given its position in the list, as a button. */
	bool drawButton(int index, float size, bool selected);
};

} // namespace dev
