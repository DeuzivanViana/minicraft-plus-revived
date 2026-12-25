#include "platform/Image.h"

#include <SDL3/SDL.h>

#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 8192
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "stb_image_write.h"

namespace platform {

static constexpr int OPAQUE = static_cast<int>(0xFF000000);

/** Multiplies two values between 0 and 255, where 255 stands for one. */
static int multiply(int a, int b) { return (a * b + 127) / 255; }

/** Mixes a color, which has its own alpha, into an opaque pixel. */
static void blendPixel(int& target, int color, int alpha) {
	if (alpha == 0) return;
	int result = OPAQUE;
	for (int shift = 0; shift <= 16; shift += 8) {
		int mixed = multiply(color >> shift & 0xFF, alpha) + multiply(target >> shift & 0xFF, 255 - alpha);
		result |= mixed << shift;
	}
	target = result;
}

static int toAlpha(float opacity) { return static_cast<int>(opacity * 255 + 0.5f); }

Image::Image(int width, int height) : width(width), height(height), pixels(width * height) {}

Array<int> Image::getRGB(int x, int y, int w, int h, Array<int> target, int offset, int scanSize) {
	if (target == nullptr) target = Array<int>(offset + h * scanSize);
	for (int row = 0; row < h; row++)
		for (int column = 0; column < w; column++) target[offset + row * scanSize + column] = pixels[(y + row) * width + x + column];
	return target;
}

void Image::fillRect(int x, int y, int w, int h, int rgb) {
	int left = Math::max(x, 0), right = Math::min(x + w, width);
	if (left >= right) return;
	for (int row = Math::max(y, 0); row < Math::min(y + h, height); row++)
		std::fill(pixels.data() + row * width + left, pixels.data() + row * width + right, rgb | OPAQUE);
}

void Image::drawRect(int x, int y, int w, int h, int rgb) {
	if (w < 0 || h < 0) return;
	fillRect(x, y, w + 1, 1, rgb);
	fillRect(x, y + h, w + 1, 1, rgb);
	fillRect(x, y, 1, h + 1, rgb);
	fillRect(x + w, y, 1, h + 1, rgb);
}

void Image::drawLine(int x0, int y0, int x1, int y1, int rgb) {
	int dx = Math::abs(x1 - x0), dy = -Math::abs(y1 - y0);
	int stepX = x0 < x1 ? 1 : -1, stepY = y0 < y1 ? 1 : -1;
	int error = dx + dy;
	while (true) {
		fillRect(x0, y0, 1, 1, rgb);
		if (x0 == x1 && y0 == y1) return;
		int twice = 2 * error;
		if (twice >= dy) {
			error += dy;
			x0 += stepX;
		}
		if (twice <= dx) {
			error += dx;
			y0 += stepY;
		}
	}
}

void Image::blendRect(int x, int y, int w, int h, int rgb, float opacity) {
	int alpha = toAlpha(opacity);
	if (alpha == 0) return;
	// The result only depends on the old value of a channel, and there are only 256 of them.
	int table[3][256];
	for (int channel = 0; channel < 3; channel++)
		for (int value = 0; value < 256; value++) {
			int pixel = value << 8 * channel;
			blendPixel(pixel, rgb, alpha);
			table[channel][value] = pixel & 0xFF << 8 * channel;
		}
	for (int row = Math::max(y, 0); row < Math::min(y + h, height); row++)
		for (int column = Math::max(x, 0); column < Math::min(x + w, width); column++) {
			int& pixel = pixels.data()[row * width + column];
			pixel = OPAQUE | table[0][pixel & 0xFF] | table[1][pixel >> 8 & 0xFF] | table[2][pixel >> 16 & 0xFF];
		}
}

void Image::blendImage(Image* image, int x, int y, float opacity) {
	int extra = toAlpha(opacity);
	for (int row = Math::max(-y, 0); row < image->height && y + row < height; row++) {
		const int* source = image->pixels.data() + row * image->width;
		int* target = pixels.data() + (y + row) * width + x;
		for (int column = Math::max(-x, 0); column < image->width && x + column < width; column++)
			blendPixel(target[column], source[column], multiply(ushr(source[column], 24), extra));
	}
}

void Image::drawImage(Image* image, int x, int y, int w, int h) {
	for (int row = Math::max(-y, 0); row < h && y + row < height; row++) {
		int sourceY = static_cast<int>(static_cast<int64_t>(row) * image->height / h);
		for (int column = Math::max(-x, 0); column < w && x + column < width; column++) {
			int sourceX = static_cast<int>(static_cast<int64_t>(column) * image->width / w);
			pixels[(y + row) * width + x + column] = image->pixels[sourceY * image->width + sourceX] | OPAQUE;
		}
	}
}

void Image::fillRadialGradient(int x, int y, int radius, Array<float> fractions, Array<int> alphas) {
	if (radius <= 0) return;
	int last = fractions.length - 1;
	for (int row = Math::max(y - radius, 0); row < Math::min(y + radius, height); row++) {
		for (int column = Math::max(x - radius, 0); column < Math::min(x + radius, width); column++) {
			double dx = column + 0.5 - x, dy = row + 0.5 - y;
			double distance = std::sqrt(dx * dx + dy * dy) / radius;
			if (distance >= 1) continue;
			int stop = Math::min(static_cast<int>(distance * last), last - 1);
			while (stop > 0 && distance < fractions[stop]) stop--;
			while (stop < last - 1 && distance >= fractions[stop + 1]) stop++;
			double position = (distance - fractions[stop]) / (fractions[stop + 1] - fractions[stop]);
			int alpha = static_cast<int>(alphas[stop] + (alphas[stop + 1] - alphas[stop]) * position + 0.5);
			blendPixel(pixels[row * width + column], 0xFFFFFF, alpha);
		}
	}
}

Image* ImageFile::read(ByteStream* stream) {
	if (!stream) throw new IllegalArgumentException(u"input == null!"_s);
	int width = 0, height = 0, channels = 0;
	stbi_uc* data = stbi_load_from_memory(stream->bytes.data(), stream->bytes.length, &width, &height, &channels, 4);
	if (!data) throw new IOException(u"Unable to read the image: "_s + String::fromUtf8(std::string(stbi_failure_reason())));
	Image* image = new Image(width, height);
	Array<int> pixels = image->getPixels();
	for (int i = 0; i < pixels.length; i++) {
		const stbi_uc* color = data + static_cast<std::ptrdiff_t>(i) * 4;
		pixels[i] = static_cast<int>(static_cast<unsigned>(color[3]) << 24 | static_cast<unsigned>(color[0]) << 16 | static_cast<unsigned>(color[1]) << 8 | color[2]);
	}
	stbi_image_free(data);
	return image;
}

Image* ImageFile::read(ByteStream* stream, int width, int height) {
	int actualWidth = 0, actualHeight = 0, channels = 0;
	if (!stbi_info_from_memory(stream->bytes.data(), stream->bytes.length, &actualWidth, &actualHeight, &channels)) throw new IOException(u"This is not an image"_s);
	if (actualWidth != width || actualHeight != height) throw new IOException(u"The size of the image has to be "_s + width + u"x"_s + height);
	return read(stream);
}

void ImageFile::writePng(Image* image, File* file, bool transparent) {
	const int channels = transparent ? 4 : 3;
	Array<int> pixels = image->getPixels();
	Array<uint8_t> colors(pixels.length * channels);
	for (int i = 0; i < pixels.length; i++) {
		for (int k = 0; k < 3; k++) colors[i * channels + k] = static_cast<uint8_t>(pixels[i] >> (16 - 8 * k));
		if (transparent) colors[i * 4 + 3] = static_cast<uint8_t>(pixels[i] >> 24);
	}
	int size = 0;
	unsigned char* data = stbi_write_png_to_mem(colors.data(), image->getWidth() * channels, image->getWidth(), image->getHeight(), channels, &size);
	bool saved = data && SDL_SaveFile(file->getPath().toUtf8().c_str(), data, static_cast<std::size_t>(size));
	STBIW_FREE(data);
	if (!saved) throw new IOException(file->getPath() + u": "_s + String::fromUtf8(std::string(SDL_GetError())));
}

} // namespace platform
