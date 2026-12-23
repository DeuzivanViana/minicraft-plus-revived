#pragma once

#include "minicraft/level/biome/Biome.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ChunkManager;

class GemCaveBiome : public Biome {
public:
	GemCaveBiome();
	void generate(ChunkManager* map, int x, int y) override;
};

} // namespace minicraft
