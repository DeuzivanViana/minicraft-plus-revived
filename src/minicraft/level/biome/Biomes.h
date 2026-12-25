#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Biome;
class LevelNoise;

class Biomes : public Object {
public:
	class BiomeCollection;

protected:
	static HashMap<Integer, Biomes::BiomeCollection*>* BIOMES_LAYERS;

public:
	static void initBiomeList();
	static Biomes::BiomeCollection* getLayerBiomes(int layer);
	class BiomeCollection : public Object {
		HashMap<String, Biome*>* biomes = nullptr;

	public:
		BiomeCollection();
		Biome* getBiome(String name);
		Biome* getClosestBiome(LevelNoise* noise, int x, int y);
		void addBiome(String id, Biome* b);
		void removeBiome(String id);
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
