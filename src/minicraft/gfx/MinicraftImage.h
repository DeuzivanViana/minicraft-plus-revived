#pragma once

#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

/**
 * Although we have SpriteLinker, we still need SpriteSheet for buffering.
 * As Image is heavy. Our current rendering system still depends on this array.
 */
class MinicraftImage : public Object {
public:
	class MinicraftImageDimensionIncompatibleException;
	class MinicraftImageRequestOutOfBoundsException;

	/**
	 * Each sprite tile size.
	 */
	static constexpr int boxWidth = 8;
	int width = 0;     // Width and height of the sprite sheet
	int height = 0;    // Width and height of the sprite sheet
	Array<int> pixels; // Integer array of the image's pixels

	/**
	 * Initializes a `MinicraftImage` instance from the provided size.
	 * All values are filled with zero after construction.
	 * @param width the final width of this image
	 * @param height the final height of this image
	 * @throws IllegalArgumentException if either `width` or `height` is zero or negative
	 */
	MinicraftImage(int width, int height);

	/**
	 * Constructs a `MinicraftImage` with the maximum size of dimension supplied from the source `Image`.
	 * @param image the `Image` to be constructed from
	 * @see LinkedSprite
	 */
	explicit MinicraftImage(platform::Image* image);

	/**
	 * Constructs a `MinicraftImage` with the given size from the source `Image`.
	 * If the requested size is out of the source's dimension, the remaining values will be left `0`.
	 * @param image the `Image` to be constructed from
	 * @param width  the requested width for this image, must be a non-zero natural number
	 * @param height the requested height for this image, must be a non-zero natural number
	 * @throws IllegalArgumentException if either `width` or `height` is zero or negative
	 * @see LinkedSprite
	 */
	MinicraftImage(platform::Image* image, int width, int height);

	/**
	 * Creates a `MinicraftImage` from the provided image with default dimension validation.
	 * @param image the `Image` to be constructed from
	 * @return the constructed `Minicraft`
	 * @throws MinicraftImageDimensionIncompatibleException if the image's dimension is not a multiple of 8
	 */
	static MinicraftImage* createDefaultCompatible(platform::Image* image);

	/**
	 * Validates if the provided image is compatible with the game's general sprite rendering system.
	 * @param image The image to be validated
	 * @throws MinicraftImageDimensionIncompatibleException if the image's dimension is not a multiple of 8
	 */
	static void validateImageDimension(platform::Image* image);

	/**
	 * Validates if the provided image is respective to the required size.
	 * @param image The image to be validated
	 * @param width The requested width
	 * @param height The requested height
	 * @throws MinicraftImageRequestOutOfBoundsException if the requested size is out of the image's dimension
	 */
	static void validateImageDimension(platform::Image* image, int width, int height);
	class MinicraftImageDimensionIncompatibleException : public Exception {
		int width = 0;
		int height = 0;

	public:
		MinicraftImageDimensionIncompatibleException(int width, int height);
		int getWidth();
		int getHeight();
	};

	class MinicraftImageRequestOutOfBoundsException : public Exception {
		int srcW = 0;
		int srcH = 0;
		int rqtW = 0;
		int rqtH = 0;

	public:
		MinicraftImageRequestOutOfBoundsException(int srcW, int srcH, int rqtW, int rqtH);
		int getSourceWidth();
		int getSourceHeight();
		int getRequestedWidth();
		int getRequestedHeight();
	};
};

} // namespace minicraft
