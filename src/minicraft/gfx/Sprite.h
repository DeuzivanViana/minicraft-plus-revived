#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class MinicraftImage;

/**
 * This class represents a group of pixels on their sprite sheet(s).
 */
class Sprite : public Object {
public:
	class Px;

	/**
	 * This class needs to store a list of similar segments that make up a sprite, just once for everything. There's usually four groups, but the components are:
	 * -spritesheet location (x, y)
	 * -mirror type
	 * <p>
	 * That's it!
	 * The screen's render method only draws one 8x8 pixel of the spritesheet at a time, so the "sprite size" will be determined by how many repetitions of the above group there are.
	 */
	Array<Array<Sprite::Px*>> spritePixels;
	int color = -1;
	// spritePixels is arranged so that the pixels are in their correct positions relative to the top left of the full sprite. This means that their render positions are built-in to the array.
	explicit Sprite(Array<Array<Sprite::Px*>> pixels);
	String toString() override;

	/**
	 * This class represents a pixel on the sprite sheet.
	 */
	class Px : public Object {
	public:
		int x = 0;
		int y = 0;
		int mirror = 0;
		MinicraftImage* sheet = nullptr;
		Px(int sheetX, int sheetY, int mirroring, MinicraftImage* sheet);
		String toString() override;
	};
};

} // namespace minicraft
