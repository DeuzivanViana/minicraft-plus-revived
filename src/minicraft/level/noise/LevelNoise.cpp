#include "minicraft/level/noise/LevelNoise.h"

#include "minicraft/util/Simplex.h"

namespace minicraft {

static constexpr double SCALES[] = {1, 4, 8, 16, 32, 64, 128, 512, 2048, 8192};
static constexpr int SCALE_COUNT = 10;

LevelNoise::LevelNoise(int64_t seed, int xOffset, int yOffset, int zOffset, int w, int h, int layers) {
	if (layers < 3) {
		throw new InvalidParameterException(u"LevelNoise must have at least 3 layers of noise available (temperature, height, humidity)"_s);
	}

	noise = new Simplex(seed);
	this->w = w;
	this->h = h;
	this->layers = layers;
	this->xOffset = xOffset;
	this->yOffset = yOffset;
	this->zOffset = zOffset;
	planes = newArray<Array<double>>(SCALE_COUNT * layers);
}

LevelNoise::LevelNoise(int64_t seed, int xOffset, int yOffset, int zOffset, int w, int h)
	: LevelNoise(seed, xOffset, yOffset, zOffset, w, h, 10) {}

Array<double> LevelNoise::createPlane(int scaleIndex, int layer) {
	Array<double> plane(w * h);
	double scale = SCALES[scaleIndex];
	double z = (layer + zOffset + layers * scaleIndex) * NOISE_LAYER_DIFF;
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			plane[x + y * w] = noise->noise3((x + xOffset) / scale, (y + yOffset) / scale, z);
		}
	}
	return plane;
}

double LevelNoise::sample(int scaleIndex, int x, int y, int layer) {
	if (layer < 0 || layer >= layers) {
		throw new IndexOutOfBoundsException(u"Layer out of bounds!"_s);
	}
	Array<double>& plane = planes[scaleIndex * layers + layer];
	if (plane == nullptr) {
		plane = createPlane(scaleIndex, layer);
	}
	return plane[(x & (w - 1)) + (y & (h - 1)) * w];
}

int LevelNoise::getLayers() {
	return layers;
}

double LevelNoise::getTileNoise(int x, int y, int layer) {
	return sample(0, x, y, layer);
}

double LevelNoise::getScale4Noise(int x, int y, int layer) {
	return sample(1, x, y, layer);
}

double LevelNoise::getScale8Noise(int x, int y, int layer) {
	return sample(2, x, y, layer);
}

double LevelNoise::getScale16Noise(int x, int y, int layer) {
	return sample(3, x, y, layer);
}

double LevelNoise::getScale32Noise(int x, int y, int layer) {
	return sample(4, x, y, layer);
}

double LevelNoise::getScale64Noise(int x, int y, int layer) {
	return sample(5, x, y, layer);
}

double LevelNoise::getScale128Noise(int x, int y, int layer) {
	return sample(6, x, y, layer);
}

double LevelNoise::getScale512Noise(int x, int y, int layer) {
	return sample(7, x, y, layer);
}

double LevelNoise::getScale2048Noise(int x, int y, int layer) {
	return sample(8, x, y, layer);
}

double LevelNoise::getScale8192Noise(int x, int y, int layer) {
	return sample(9, x, y, layer);
}

double LevelNoise::octave(int x, int y, int layer, double scale1, double scale4, double scale8, double scale16, double scale32,
	double scale64, double scale128, double scale512, double scale2048, double scale8192) {
	return getTileNoise(x, y, layer) * scale1 + getScale4Noise(x, y, layer) * scale4 + getScale8Noise(x, y, layer) * scale8
		   + getScale16Noise(x, y, layer) * scale16 + getScale32Noise(x, y, layer) * scale32 + getScale64Noise(x, y, layer) * scale64
		   + getScale128Noise(x, y, layer) * scale128 + getScale512Noise(x, y, layer) * scale512
		   + getScale2048Noise(x, y, layer) * scale2048 + getScale8192Noise(x, y, layer) * scale8192;
}

double LevelNoise::getTemperature(int x, int y) {
	return octave(x, y, layers - 1, 0.01, 0.02, 0.04, 0.08, 0.16, 0.32, 0.64, 0.05, 0.04, 0.01);
}

double LevelNoise::getHeight(int x, int y) {
	return octave(x, y, layers - 2, 0.005, 0.01, 0.02, 0.01, 0.02, 0.05, 0.1, 0.2, 0.7, 0.2);
}

double LevelNoise::getHumidity(int x, int y) {
	return octave(x, y, layers - 3, 0.02, 0.04, 0.07, 0.1, 0.4, 0.3, 0.1, 0.05, 0.02, 0.01);
}

} // namespace minicraft
