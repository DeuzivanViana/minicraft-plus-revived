#include "minicraft/gfx/Screen.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Sprite.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "platform/Platform.h"

namespace minicraft {

int Screen::w = 0;
int Screen::h = 0;
Point* Screen::center = nullptr;

void Screen::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();

	w = Renderer::WIDTH;
	h = Renderer::HEIGHT;
	center = new Point(w / 2, h / 2);
}

Screen::Screen(platform::Image* image) {
	renderings = new ArrayDeque<Screen::Rendering*>();
	/// Screen width and height are determined by the actual game window size, meaning the screen is only as big as the window.buffer = new Image(Screen.w, Screen.h);
	this->image = image;
	pixels = image->getPixels();
	lightOverlay = new Screen::LightOverlay(image->getWidth(), image->getHeight());
}

void Screen::queue(Screen::Rendering* rendering) {
	renderings->add(rendering);
}

void Screen::clear(int color) {
	// Turns each pixel into a single color (clearing the screen!)
	if (color == 0) {
		queueClearRendering(new Screen::PlainClearRendering());
	} else {
		queueClearRendering(new Screen::SolidClearRendering(color));
	}
}

void Screen::queueClearRendering(Screen::ClearRendering* clearRendering) {
	lastClearRendering = clearRendering;
	queue(clearRendering);
}

void Screen::flush() {
	Screen::Rendering* rendering = nullptr;
	do {                                // Skips until the latest clear rendering is obtained.
		rendering = renderings->poll(); // This can prevent redundant renderings operated.
		if (rendering == nullptr) {
			return;
		}
	} while (toObject(rendering) != toObject(lastClearRendering));
	do { // Renders all renderings until all are operated.
		rendering->render(image);
	} while ((rendering = renderings->poll()) != nullptr);
}

void Screen::render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet) {
	render(xp, yp, xt, yt, bits, sheet, -1);
}

void Screen::render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint) {
	render(xp, yp, xt, yt, bits, sheet, whiteTint, false);
}

void Screen::render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint, bool fullbright) {
	render(xp, yp, xt, yt, bits, sheet, whiteTint, fullbright, 0);
}

void Screen::render(int xp, int yp, SpriteLinker::LinkedSprite* sprite) {
	render(xp, yp, sprite->getSprite());
}

void Screen::render(int xp, int yp, Sprite* sprite) {
	render(xp, yp, sprite, false);
}

void Screen::render(int xp, int yp, Sprite* sprite, bool fullbright) {
	render(xp, yp, sprite, 0, fullbright, 0);
}

void Screen::render(int xp, int yp, Sprite* sprite, int mirror, bool fullbright) {
	render(xp, yp, sprite, mirror, fullbright, 0);
}

void Screen::render(int xp, int yp, Sprite* sprite, int mirror, bool fullbright, int color) {
	bool mirrorX = (mirror & BIT_MIRROR_X) > 0; // Horizontally.
	bool mirrorY = (mirror & BIT_MIRROR_Y) > 0; // Vertically.
	for (int r = 0; r < sprite->spritePixels.length; r++) {
		int lr = mirrorY ? sprite->spritePixels.length - 1 - r : r;
		for (int c = 0; c < sprite->spritePixels[lr].length; c++) {
			Sprite::Px* px = sprite->spritePixels[lr][mirrorX ? sprite->spritePixels[lr].length - 1 - c : c];
			render(xp + c * 8, yp + r * 8, px, mirror, sprite->color, fullbright, color);
		}
	}
}

void Screen::render(int xp, int yp, Sprite::Px* pixel) {
	render(xp, yp, pixel, -1);
}

void Screen::render(int xp, int yp, Sprite::Px* pixel, int whiteTint) {
	render(xp, yp, pixel, 0, whiteTint);
}

void Screen::render(int xp, int yp, Sprite::Px* pixel, int mirror, int whiteTint) {
	render(xp, yp, pixel, mirror, whiteTint, false);
}

void Screen::render(int xp, int yp, Sprite::Px* pixel, int mirror, int whiteTint, bool fullbright) {
	render(xp, yp, pixel, mirror, whiteTint, fullbright, 0);
}

void Screen::render(int xp, int yp, Sprite::Px* pixel, int mirror, int whiteTint, bool fullbright, int color) {
	render(xp, yp, pixel->x, pixel->y, pixel->mirror ^ mirror, pixel->sheet, whiteTint, fullbright, color);
}

void Screen::render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint, bool fullbright, int color) {
	if (sheet == nullptr) {
		return;
	} // Verifying that sheet is not null.

	// xp and yp are originally in level coordinates, but offset turns them to screen coordinates.
	// xOffset and yOffset account for screen offset
	render(xp - xOffset, yp - yOffset, xt * 8, yt * 8, 8, 8, sheet, bits, whiteTint, fullbright, color);
}

void Screen::render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet) {
	render(xp, yp, xt, yt, tw, th, sheet, 0);
}

void Screen::render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors) {
	render(xp, yp, xt, yt, tw, th, sheet, mirrors, -1);
}

void Screen::render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors, int whiteTint) {
	render(xp, yp, xt, yt, tw, th, sheet, mirrors, whiteTint, false);
}

void Screen::render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors, int whiteTint, bool fullbright) {
	render(xp, yp, xt, yt, tw, th, sheet, mirrors, whiteTint, fullbright, 0);
}

void Screen::render(
	int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors, int whiteTint, bool fullBright, int color) {
	if (sheet == nullptr) {
		return;
	} // Verifying that sheet is not null.

	// Validation check
	if (xt + tw > sheet->width && yt + th > sheet->height) {
		render(xp, yp, 0, 0, mirrors, Renderer::spriteLinker->missingSheet(SpriteLinker::SpriteType::Item));
		return;
	}

	xp += origin;
	if (xp >= image->getWidth() || yp >= image->getHeight() || xp + tw <= 0 || yp + th <= 0) {
		return;
	} // Outside of the screen

	queue(new Screen::SpriteRendering(this, xp, yp, xt, yt, tw, th, mirrors, whiteTint, fullBright, color, sheet));
}

void Screen::fillRect(int xp, int yp, int w, int h, int color) {
	queue(new Screen::FillRectRendering(origin + xp, yp, w, h, color));
}

void Screen::drawRect(int xp, int yp, int w, int h, int color) {
	queue(new Screen::DrawRectRendering(origin + xp, yp, w, h, color));
}

void Screen::blendRect(int xp, int yp, int w, int h, int color, float opacity) {
	const int left = origin + xp;
	queue(lambda<Screen::Rendering>([=](platform::Image* target) { target->blendRect(left, yp, w, h, color, opacity); }));
}

void Screen::drawAxisLine(int xp, int yp, int axis, int l, int color) {
	switch (axis) {
		case 0:
			queue(new Screen::DrawLineRendering(origin + xp, yp, origin + xp + l, yp, color));
			break;
		case 1:
			queue(new Screen::DrawLineRendering(origin + xp, yp, origin + xp, yp + l, color));
			break;
	}
}

void Screen::drawLine(int x0, int y0, int x1, int y1, int color) {
	queue(new Screen::DrawLineRendering(origin + x0, y0, origin + x1, y1, color));
}

void Screen::drawLineSpecial(int x0, int y0, int axis, int l) {
	queue(new Screen::DrawLineSpecialRendering(this, origin + x0, y0, l, axis));
}

void Screen::setOffset(int xOffset, int yOffset) {
	// This is called in few places, one of which is level.renderBackground, right before all the tiles are rendered. The offset is determined by the Game class (this only place renderBackground is called), by using the screen's width and the player's position in the level.
	// In other words, the offset is a conversion factor from level coordinates to screen coordinates. It makes a certain coord in the level the upper left corner of the screen, when subtracted from the tile coord.

	this->xOffset = xOffset;
	this->yOffset = yOffset;
}

void Screen::drawPicture(Array<int> picture, int width) {
	queue(lambda<Screen::Rendering>([=](platform::Image* target) {
		Array<int> pixels = target->getPixels();
		const int shift = (target->getWidth() - width) / 2;
		for (int y = 0; y < target->getHeight(); y++) {
			for (int x = Math::max(0, -shift); x < width && x + shift < target->getWidth(); x++) {
				pixels[y * target->getWidth() + x + shift] = picture[y * width + x];
			}
		}
	}));
}

void Screen::setArea(int left, int width) {
	origin = left;
	w = width;
}

void Screen::overlay(int currentLevel, int xa, int ya) {
	double darkFactor = 0;
	if (currentLevel >= 3 && currentLevel < 5) {
		int transTime = Updater::dayLength / 4;
		double relTime = (modulo(Updater::tickCount, transTime)) * 1.0 / transTime;

		switch (Updater::getTime()->ordinal()) {
			case Updater::Time::ORD_Morning:
				darkFactor = Updater::pastDay1 ? (1 - relTime) * MAXDARK : 0;
				break;
			case Updater::Time::ORD_Day:
				darkFactor = 0;
				break;
			case Updater::Time::ORD_Evening:
				darkFactor = relTime * MAXDARK;
				break;
			case Updater::Time::ORD_Night:
				darkFactor = MAXDARK;
				break;
		}

		if (currentLevel > 3) {
			darkFactor -= (darkFactor < 10 ? darkFactor : 10);
		}
	} else if (currentLevel >= 5) {
		darkFactor = MAXDARK;
	}

	// The Integer array of pixels to overlay the screen with.
	queue(new Screen::OverlayRendering(this, currentLevel, xa, ya, darkFactor));
}

void Screen::renderLight(int x, int y, int r) {
	// Applies offsets:
	lightOverlay->renderLight(origin + x - xOffset, y - yOffset, r);
}

Screen::SolidClearRendering::SolidClearRendering(int color) {
	this->color = color;
}

void Screen::SolidClearRendering::render(platform::Image* target) {
	target->fillRect(0, 0, target->getWidth(), target->getHeight(), color);
}

void Screen::PlainClearRendering::render(platform::Image* target) {
	target->fillRect(0, 0, target->getWidth(), target->getHeight(), Color::BLACK);
}

Screen::SpriteRendering::SpriteRendering(Screen* outer, int xp, int yp, int xt, int yt, int tw, int th, int mirrors, int whiteTint,
	bool fullBright, int color, MinicraftImage* sheet)
	: outer(outer) {
	this->xp = xp;
	this->yp = yp;
	this->xt = xt;
	this->yt = yt;
	this->tw = tw;
	this->th = th;
	this->mirrors = mirrors;
	this->whiteTint = whiteTint;
	this->fullBright = fullBright;
	this->color = color;
	this->sheet = sheet;
}

void Screen::SpriteRendering::render(platform::Image* target) {
	// Determines if the image should be mirrored...
	bool mirrorX = (mirrors & BIT_MIRROR_X) > 0; // Horizontally.
	bool mirrorY = (mirrors & BIT_MIRROR_Y) > 0; // Vertically.
	int left = Math::max(-xp, 0), right = Math::min(tw, target->getWidth() - xp), top = Math::max(-yp, 0), bottom = Math::min(th, target->getHeight() - yp); // On the screen
	if (left >= right || top >= bottom) {
		return;
	}
	for (int y = top; y < bottom; ++y) { // Relative
		// Source relative; reverse if necessary
		int row = xt + (yt + (mirrorY ? th - 1 - y : y)) * sheet->width;
		(void)sheet->pixels[row]; // Checks the bounds of the row, so that its pixels need no check.
		(void)sheet->pixels[row + tw - 1];
		const int* source = sheet->pixels.data() + row;
		int* pixels = outer->pixels.data() + (yp + y) * target->getWidth() + xp;
		for (int x = left; x < right; ++x) {
			int col = source[mirrorX ? tw - 1 - x : x]; // Gets the color of the current pixel from the value stored in the sheet.
			if (col >> 24 == 0) {
				continue;
			} // if transparent
			if (whiteTint != -1 && col == 0x1FFFFFF) {
				// If this is white, write the whiteTint over it
				pixels[x] = Color::upgrade(whiteTint);
			} else if (fullBright) {
				pixels[x] = Color::WHITE;
			} else {
				// Inserts the colors into the image
				pixels[x] = color != 0 ? color : Color::upgrade(col);
			}
		}
	}
}

Screen::FillRectRendering::FillRectRendering(int xp, int yp, int w, int h, int color) {
	this->xp = xp;
	this->yp = yp;
	this->w = w;
	this->h = h;
	this->color = color;
}

void Screen::FillRectRendering::render(platform::Image* target) {
	target->fillRect(xp, yp, w, h, color);
}

Screen::DrawRectRendering::DrawRectRendering(int xp, int yp, int w, int h, int color) {
	this->xp = xp;
	this->yp = yp;
	this->w = w;
	this->h = h;
	this->color = color;
}

void Screen::DrawRectRendering::render(platform::Image* target) {
	target->drawRect(xp, yp, w, h, color);
}

Screen::DrawLineRendering::DrawLineRendering(int x0, int y0, int x1, int y1, int color) {
	this->x0 = x0;
	this->y0 = y0;
	this->x1 = x1;
	this->y1 = y1;
	this->color = color;
}

void Screen::DrawLineRendering::render(platform::Image* target) {
	target->drawLine(x0, y0, x1, y1, color);
}

Screen::DrawLineSpecialRendering::DrawLineSpecialRendering(Screen* outer, int x0, int y0, int l, int axis) : outer(outer) {
	this->x0 = x0;
	this->y0 = y0;
	this->l = l;
	this->axis = axis;
}

void Screen::DrawLineSpecialRendering::render(platform::Image* target) {
	switch (axis) {
		case 0:
			for (int i = 0; i < l; i++) { // 1 pixel high and 8 pixel wide
				int idx = x0 + i + y0 * target->getWidth();
				outer->pixels[idx] = Color::getLightnessFromRGB(outer->pixels[idx]) >= 0.5 ? Color::BLACK : Color::WHITE;
			}
			break;
		case 1:
			for (int i = 0; i < l; i++) { // 8 pixel high and 1 pixel wide
				int idx = x0 + (y0 + i) * target->getWidth();
				outer->pixels[idx] = Color::getLightnessFromRGB(outer->pixels[idx]) >= 0.5 ? Color::BLACK : Color::WHITE;
			}
			break;
	}
}

Screen::OverlayRendering::OverlayRendering(Screen* outer, int currentLevel, int xa, int ya, double darkFactor) : outer(outer) {
	this->currentLevel = currentLevel;
	this->xa = xa;
	this->ya = ya;
	this->darkFactor = darkFactor;
}

void Screen::OverlayRendering::render(platform::Image* target) {
	double alpha = outer->lightOverlay->getOverlayOpacity(currentLevel, darkFactor);
	target->blendRect(0, 0, target->getWidth(), target->getHeight(), Color::WHITE, 0.02f); // Lightening
	if (alpha > 0) {
		target->blendImage(outer->lightOverlay->render(xa, ya), 0, 0, (float)alpha); // Shaders
	} else {
		outer->lightOverlay->lights->clear();
	}
}

Array<int> Screen::LightOverlay::dither;

void Screen::LightOverlay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	dither = Array<int> {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
}

Screen::LightOverlay::LightOverlay(int width, int height) : width(width), height(height) {
	buffer = new platform::Image(width, height);
	overlay = new platform::Image(width, height);
	lights = new HashMap<Point*, Integer>();
	olPixels = overlay->getPixels();
	graFractions = newArray<float>(51);
	graAlphas = newArray<int>(51);
	for (int i = 0; i <= 50; ++i) {
		graFractions[i] = i / 50.0f;
		// The alpha is 255 - trunc((i / 50)^4 * 255), calculated by integers to stay exact.
		graAlphas[i] = 255 - (int)((int64_t)i * i * i * i * 255 / (50LL * 50 * 50 * 50));
	}
}

double Screen::LightOverlay::getOverlayOpacity(int currentLevel, double darkFactor) {
	// The above if statement is simply comparing the light level stored in oPixels with the minimum light level stored in dither. if it is determined that the oPixels[i] is less than the minimum requirements, the pixel is considered "dark", and the below is executed...
	if (currentLevel < 3) { // if in caves...
		// in the caves, not being lit means being pitch black.
		return 1;
	} else {
		// Outside the caves, not being lit simply means being darker.
		return darkFactor / 160; // darkens the color one shade.
	}
}

void Screen::LightOverlay::renderLight(int x, int y, int r) {
	lights->put(new Point(x, y), Integer(r));
}

bool Screen::LightOverlay::allTrue(Array<bool> values) {
	for (bool value : values) {
		if (!value) {
			return false;
		}
	}
	return true;
}

platform::Image* Screen::LightOverlay::render(int xa, int ya) {
	buffer->fillRect(0, 0, width, height, Color::BLACK);
	for (MapEntry<Point*, Integer>* e : *lights->entrySet()) {
		int x = e->getKey()->x;
		int y = e->getKey()->y;
		int r = e->getValue();
		Array<bool> surrounds = newArray<bool>(8);
		for (MapEntry<Point*, Integer>* other : *lights->entrySet()) {
			int xx = other->getKey()->x - x;
			int yy = other->getKey()->y - y;
			if ((xx != 0 || yy != 0) && Math::abs(xx) <= 16 && Math::abs(yy) <= 16 && r <= other->getValue()) {
				double theta = Math::atan2(yy, xx);
				if (theta < 0) {
					theta += 2 * Math::PI;
				} // Ensures it is positive.
				surrounds[toInt(theta * 4 / Math::PI)] = true;
			}
		}

		// Reduce lighting circles on screen
		if (allTrue(surrounds)) {
			buffer->fillRect(x - 8, y - 8, 16, 16, Color::WHITE);
		} else {
			buffer->fillRadialGradient(x, y, r, graFractions, graAlphas);
		}
	}
	lights->clear();

	const int* light = buffer->getPixels().data();
	int* dark = olPixels.data();
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			// Grade of lightness
			int grade = *light++ & 0xFF;
			// (a + b) & 3 acts like (a + b) % 4
			*dark++ = grade / 10 <= dither[((x + xa) & 3) + ((y + ya) & 3) * 4] ? (255 - grade) << 24 : 0;
		}
	}
	return overlay;
}

} // namespace minicraft
