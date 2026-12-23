#include "minicraft/gfx/Sprite.h"

#include "minicraft/gfx/MinicraftImage.h"

namespace minicraft {

Sprite::Sprite(Array<Array<Sprite::Px*>> pixels) {
	spritePixels = pixels;
}

String Sprite::toString() {
	StringBuilder* out = new StringBuilder(Class::of(this)->getName().replace(u"minicraft.gfx."_s, u""_s) + u"; pixels:"_s);
	for (Array<Sprite::Px*> row : spritePixels) {
		for (Sprite::Px* pixel : row) {
			out->append(u"\n"_s)->append(pixel->toString());
		}
	}
	out->append(u"\n"_s);

	return out->toString();
}

Sprite::Px::Px(int sheetX, int sheetY, int mirroring, MinicraftImage* sheet) {
	// pixelX and pixelY are the relative positions each pixel should have relative to the top-left-most pixel of the sprite.
	x = sheetX;
	y = sheetY;
	mirror = mirroring;
	this->sheet = sheet;
}

String Sprite::Px::toString() {
	return u"SpritePixel:x="_s + x + u";y="_s + y + u";mirror="_s + mirror;
}

} // namespace minicraft
