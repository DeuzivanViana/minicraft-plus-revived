#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;
class LevelNoise;

class Biome : public Object {
	float temperature = 0;
	float height = 0;
	float humidity = 0;
	float rarity = 0;

public:
	Biome(float temperature, float height, float humidity, float rarity);
	Biome(float temperature, float height, float humidity);
	float getTemperature();
	float getHeight();
	float getHumidity();
	float getRarity();
	virtual float getGenerationWeight(LevelNoise* noise, int tx, int ty);
	virtual void generate(ChunkManager* map, int x, int y) = 0;
};

} // namespace minicraft
