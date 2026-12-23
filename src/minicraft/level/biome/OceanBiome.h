#pragma once

#include "minicraft/level/biome/Biome.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;
class LevelNoise;

class OceanBiome : public Biome {
public:
	OceanBiome();
	void generate(ChunkManager* map, int x, int y) override;
	float getGenerationWeight(LevelNoise* noise, int x, int y) override;
};

} // namespace minicraft
