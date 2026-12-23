#include "minicraft/level/biome/Biome.h"

#include "minicraft/level/noise/LevelNoise.h"

namespace minicraft {

Biome::Biome(float temperature, float height, float humidity, float rarity) {
	this->temperature = temperature;
	this->height = height;
	this->humidity = humidity;
	this->rarity = rarity;
}

Biome::Biome(float temperature, float height, float humidity) : Biome(temperature, height, humidity, 1.0f) {}

float Biome::getTemperature() {
	return temperature;
}

float Biome::getHeight() {
	return height;
}

float Biome::getHumidity() {
	return humidity;
}

float Biome::getRarity() {
	return rarity;
}

float Biome::getGenerationWeight(LevelNoise* noise, int tx, int ty) {
	float x = (float)noise->getTemperature(tx, ty) - temperature;
	float y = (float)noise->getHeight(tx, ty) - height;
	float z = (float)noise->getHumidity(tx, ty) - humidity;
	return rarity / (x * x + y * y + z * z);
}

} // namespace minicraft
