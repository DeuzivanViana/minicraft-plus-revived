#include "minicraft/level/biome/Biomes.h"

#include "minicraft/level/LevelGen.h"
#include "minicraft/level/biome/Biome.h"
#include "minicraft/level/biome/DesertBiome.h"
#include "minicraft/level/biome/DungeonBiome.h"
#include "minicraft/level/biome/ForestBiome.h"
#include "minicraft/level/biome/GemCaveBiome.h"
#include "minicraft/level/biome/GoldCaveBiome.h"
#include "minicraft/level/biome/IronCaveBiome.h"
#include "minicraft/level/biome/LavaStoneCaveBiome.h"
#include "minicraft/level/biome/OceanBiome.h"
#include "minicraft/level/biome/RiverBankBiome.h"
#include "minicraft/level/biome/RiverBiome.h"
#include "minicraft/level/biome/RockBiome.h"
#include "minicraft/level/biome/SkyBiome.h"
#include "minicraft/level/biome/SurfaceBiome.h"
#include "minicraft/level/noise/LevelNoise.h"

namespace minicraft {

HashMap<Integer, Biomes::BiomeCollection*>* Biomes::BIOMES_LAYERS = nullptr;

void Biomes::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	BIOMES_LAYERS = new HashMap<Integer, Biomes::BiomeCollection*>();
}

void Biomes::initBiomeList() {
	// Logging.SOMETHING.debug("Initializing biome list...");

	BIOMES_LAYERS->put(Integer(LevelGen::SKY_LEVEL), new Biomes::BiomeCollection());
	BIOMES_LAYERS->put(Integer(LevelGen::SURFACE_LEVEL), new Biomes::BiomeCollection());
	BIOMES_LAYERS->put(Integer(LevelGen::IRON_LEVEL), new Biomes::BiomeCollection());
	BIOMES_LAYERS->put(Integer(LevelGen::GOLD_LEVEL), new Biomes::BiomeCollection());
	BIOMES_LAYERS->put(Integer(LevelGen::GEM_LEVEL), new Biomes::BiomeCollection());
	BIOMES_LAYERS->put(Integer(LevelGen::DUNGEON_LEVEL), new Biomes::BiomeCollection());

	getLayerBiomes(LevelGen::SKY_LEVEL)->addBiome(u"Sky"_s, new SkyBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"Surface"_s, new SurfaceBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"Desert"_s, new DesertBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"Forest"_s, new ForestBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"Ocean"_s, new OceanBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"River"_s, new RiverBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"RiverBank"_s, new RiverBankBiome());
	getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(u"Rock"_s, new RockBiome());

	// Iron is more abundant
	getLayerBiomes(LevelGen::IRON_LEVEL)->addBiome(u"IronCave1"_s, new IronCaveBiome());

	// Gold is more abundant, iron can still be found
	getLayerBiomes(LevelGen::GOLD_LEVEL)->addBiome(u"IronCave2"_s, new IronCaveBiome());
	getLayerBiomes(LevelGen::GOLD_LEVEL)->addBiome(u"GoldCave1"_s, new GoldCaveBiome());

	// Gems are more abundant, gold and lava stone can be found
	getLayerBiomes(LevelGen::GEM_LEVEL)->addBiome(u"GemCave1"_s, new GemCaveBiome());
	getLayerBiomes(LevelGen::GEM_LEVEL)->addBiome(u"GemCave2"_s, new GemCaveBiome());
	getLayerBiomes(LevelGen::GEM_LEVEL)->addBiome(u"LavaStone"_s, new LavaStoneCaveBiome());
	getLayerBiomes(LevelGen::GEM_LEVEL)->addBiome(u"GoldCave2"_s, new GoldCaveBiome());
	getLayerBiomes(LevelGen::DUNGEON_LEVEL)->addBiome(u"Dungeon"_s, new DungeonBiome());
}

Biomes::BiomeCollection* Biomes::getLayerBiomes(int layer) {
	return BIOMES_LAYERS->get(Integer(layer));
}

Biomes::BiomeCollection::BiomeCollection() {
	biomes = new HashMap<String, Biome*>();
}

Biome* Biomes::BiomeCollection::getBiome(String name) {
	return biomes->get(name);
}

Biome* Biomes::BiomeCollection::getClosestBiome(LevelNoise* noise, int x, int y) {
	float maxWeight = Float::NEGATIVE_INFINITY;
	Biome* closest = nullptr;
	for (Biome* b : *biomes->values()) {
		float weight = b->getGenerationWeight(noise, x, y);
		if (weight > maxWeight) {
			maxWeight = weight;
			closest = b;
		}
	}
	return closest;
}

void Biomes::BiomeCollection::addBiome(String id, Biome* b) {
	biomes->put(id, b);
}

void Biomes::BiomeCollection::removeBiome(String id) {
	biomes->remove(id);
}

} // namespace minicraft
