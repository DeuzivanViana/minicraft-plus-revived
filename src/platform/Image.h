#pragma once

#include "platform/Resources.h"

namespace platform {

/** An image whose pixels are integers in the form 0xAARRGGBB, with some drawing operations. */
class Image : public Object {
	int width, height;
	Array<int> pixels;

public:
	Image(int width, int height);

	int getWidth() { return width; }
	int getHeight() { return height; }
	/** The pixels of the image itself, not a copy. */
	Array<int> getPixels() { return pixels; }
	/** Copies a part of the image into an array, which is created if it is null. */
	Array<int> getRGB(int x, int y, int w, int h, Array<int> target, int offset, int scanSize);

	void fillRect(int x, int y, int w, int h, int rgb);
	/** Draws the outline of a rectangle. The right and bottom edges are at `x + w` and `y + h`. */
	void drawRect(int x, int y, int w, int h, int rgb);
	/** Draws a line that includes both of its ends. */
	void drawLine(int x0, int y0, int x1, int y1, int rgb);
	/** Mixes a color into a rectangle. */
	void blendRect(int x, int y, int w, int h, int rgb, float opacity);
	/** Mixes another image into this one, using its transparency and the extra opacity. */
	void blendImage(Image* image, int x, int y, float opacity);
	/** Draws another image scaled to the given size, without smoothing. */
	void drawImage(Image* image, int x, int y, int w, int h);
	/**
	 * Mixes a white circle, whose transparency depends on the distance from the center.
	 * @param fractions The distances of the color stops, as a fraction of the radius
	 * @param alphas The alpha of the color stops, from 0 to 255
	 */
	void fillRadialGradient(int x, int y, int radius, Array<float> fractions, Array<int> alphas);
};

/** Reads and writes image files. */
class ImageFile {
public:
	static Image* read(ByteStream* stream);
	/** Reads an image that has to have this size. It is checked before the memory for the pixels is taken. */
	static Image* read(ByteStream* stream, int width, int height);
	/** Writes an image without its transparency, unless that is wanted. */
	static void writePng(Image* image, File* file, bool transparent = false);
};

} // namespace platform
