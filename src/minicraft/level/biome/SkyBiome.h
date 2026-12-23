#pragma once

#include "minicraft/level/biome/Biome.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;

class SkyBiome : public Biome {
public:
	SkyBiome();
	void generate(ChunkManager* map, int x, int y) override;
};

} // namespace minicraft
