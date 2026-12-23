#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Simplex;

class LevelNoise : public Object {
	int w = 0;
	int h = 0;
	int layers = 0;
	Simplex* noise = nullptr;

	int xOffset = 0;
	int yOffset = 0;
	int zOffset = 0;

	/** The noise of each scale and layer. A plane is calculated when it is used for the first time, as most are never used. */
	Array<Array<double>> planes;
	static constexpr int NOISE_LAYER_DIFF = 100;

public:
	LevelNoise(int64_t seed, int xOffset, int yOffset, int zOffset, int w, int h, int layers);
	LevelNoise(int64_t seed, int xOffset, int yOffset, int zOffset, int w, int h);

private:
	double sample(int scaleIndex, int x, int y, int layer);
	Array<double> createPlane(int scaleIndex, int layer);

public:
	int getLayers();
	double getTileNoise(int x, int y, int layer);
	double getScale4Noise(int x, int y, int layer);
	double getScale8Noise(int x, int y, int layer);
	double getScale16Noise(int x, int y, int layer);
	double getScale32Noise(int x, int y, int layer);
	double getScale64Noise(int x, int y, int layer);
	double getScale128Noise(int x, int y, int layer);
	double getScale512Noise(int x, int y, int layer);
	double getScale2048Noise(int x, int y, int layer);
	double getScale8192Noise(int x, int y, int layer);
	double octave(int x, int y, int layer, double scale1, double scale4, double scale8, double scale16, double scale32, double scale64,
		double scale128, double scale512, double scale2048, double scale8192);
	double getTemperature(int x, int y);
	double getHeight(int x, int y);
	double getHumidity(int x, int y);
};

} // namespace minicraft
