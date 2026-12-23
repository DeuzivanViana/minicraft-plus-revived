#include "minicraft/gfx/MinicraftImage.h"

#include "platform/Platform.h"

namespace minicraft {

MinicraftImage::MinicraftImage(int width, int height) {
	if (width < 1) {
		throw new IllegalArgumentException(u"width cannot be zero or negative"_s);
	}
	if (height < 1) {
		throw new IllegalArgumentException(u"height cannot be zero or negative"_s);
	}

	this->width = width;
	this->height = height;
	pixels = newArray<int>(width * height);
}

MinicraftImage::MinicraftImage(platform::Image* image) : MinicraftImage(image, image->getWidth(), image->getHeight()) {}

MinicraftImage::MinicraftImage(platform::Image* image, int width, int height) {
	Objects::requireNonNull(image, u"image"_s);
	if (width < 1) {
		throw new IllegalArgumentException(u"width cannot be zero or negative"_s);
	}
	if (height < 1) {
		throw new IllegalArgumentException(u"height cannot be zero or negative"_s);
	}

	this->width = width;
	this->height = height;
	pixels = image->getRGB(0, 0, width, height, nullptr, 0, width); // Gets the color array of the image pixels

	// Applying the RGB array into Minicraft rendering system 25 bits RBG array.
	for (int i = 0; i < pixels.length; i++) { // Loops through all the pixels
		int red = 0;
		int green = 0;
		int blue = 0;

		// This should be a number from 0-255 that is the red of the pixel
		red = (pixels[i] & 0xff0000);

		// Same, but green
		green = (pixels[i] & 0xff00);

		// Same, but blue
		blue = (pixels[i] & 0xff);

		// This stuff is to figure out if the pixel is transparent or not
		int transparent = 1;

		// A value of 0 means transparent, a value of 1 means opaque
		if (pixels[i] >> 24 == 0x00) {
			transparent = 0;
		}

		// Actually put the data in the array
		// Uses 25 bits to store everything (8 for red, 8 for green, 8 for blue, and 1 for alpha)
		pixels[i] = (transparent << 24) + red + green + blue;
	}
}

MinicraftImage* MinicraftImage::createDefaultCompatible(platform::Image* image) {
	validateImageDimension(image);
	return new MinicraftImage(image);
}

void MinicraftImage::validateImageDimension(platform::Image* image) {
	if (image->getHeight() % 8 != 0 || image->getWidth() % 8 != 0) {
		throw new MinicraftImage::MinicraftImageDimensionIncompatibleException(image->getWidth(), image->getHeight());
	}
}

void MinicraftImage::validateImageDimension(platform::Image* image, int width, int height) {
	if (image->getWidth() < width || image->getHeight() < height) {
		throw new MinicraftImage::MinicraftImageRequestOutOfBoundsException(image->getWidth(), image->getHeight(), width, height);
	}
}

MinicraftImage::MinicraftImageDimensionIncompatibleException::MinicraftImageDimensionIncompatibleException(int width, int height) {
	this->width = width;
	this->height = height;
}

int MinicraftImage::MinicraftImageDimensionIncompatibleException::getWidth() {
	return width;
}

int MinicraftImage::MinicraftImageDimensionIncompatibleException::getHeight() {
	return height;
}

MinicraftImage::MinicraftImageRequestOutOfBoundsException::MinicraftImageRequestOutOfBoundsException(
	int srcW, int srcH, int rqtW, int rqtH) {
	this->srcW = srcW;
	this->srcH = srcH;
	this->rqtW = rqtW;
	this->rqtH = rqtH;
}

int MinicraftImage::MinicraftImageRequestOutOfBoundsException::getSourceWidth() {
	return srcW;
}

int MinicraftImage::MinicraftImageRequestOutOfBoundsException::getSourceHeight() {
	return srcH;
}

int MinicraftImage::MinicraftImageRequestOutOfBoundsException::getRequestedWidth() {
	return rqtW;
}

int MinicraftImage::MinicraftImageRequestOutOfBoundsException::getRequestedHeight() {
	return rqtH;
}

} // namespace minicraft
