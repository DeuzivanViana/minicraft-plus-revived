#pragma once

#include "minicraft/level/biome/Biome.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/mod/ModCreature.h"

namespace minicraft {

class ContentMod;
class Furniture;
class JsonReader;
class Level;
class LevelNoise;

/**
 * What mods add to land that is created. Land that exists never changes. What is added depends only on the seed, on the mod and on the place,
 * with random numbers of its own, so the rest of the land is the same as without the mod.
 *
 * The threads of `ChunkGenerator` read the lists. They may only change while no chunk is in the making.
 */
class ModLand {
public:
	static constexpr int MAX_FEATURES = 200, MAX_STRUCTURES = 200, MAX_BIOMES = 50, MAX_STRUCTURE_SIZE = 32, MAX_PARTS = 10;

	/** Where something can be. */
	struct Place {
		bool levels[6] = {}; // From the dungeon up to the sky
		Array<String> biomes; // Empty: all
	};

	/** Veins of ore, groups of plants and the like, in `features.json`. */
	class Feature : public Object {
	public:
		String name;
		Place place;
		String tile;
		Array<String> replaces;
		int chance = 100, amount = 1, size = 1;

		static Feature* read(JsonReader* entry, String fullName, ContentMod* mod);
	};

	/** What stands on a tile of a structure. */
	class Extra : public Object {
	public:
		int x = 0, y = 0;                   // Of the tile
		String tile;
		Furniture* furniture = nullptr;     // To be copied
		ModCreature::Kind* creature = nullptr;
		bool isChest = false;
		Array<ModTile::Drop> loot;
		int64_t seed = 0;                   // Of the loot
	};

	/** A small building, in `structures.json`. */
	class Structure : public Object {
	public:
		String name;
		Place place;
		int chance = 0, width = 0, height = 0;
		Array<String> on;                   // Empty: everything but water, lava and holes
		Array<String> tiles;                // In rows. Null: the land stays as it is.
		ArrayList<Extra*>* extras = new ArrayList<Extra*>();

		static Structure* read(JsonReader* entry, String fullName, ContentMod* mod);
	};

	/** A kind of land of the surface, in `biomes.json`. */
	class GroundBiome : public Biome {
		struct Part {
			String tile;
			int scale = 1;
			double from = 1;                // The noise from which on it is there
			int percent = 0;
		};
		String ground;
		Array<Part> parts;

	public:
		GroundBiome(float temperature, float height, float humidity, float rarity) : Biome(temperature, height, humidity, rarity) {}
		static GroundBiome* read(JsonReader* entry, ContentMod* mod);
		void generate(ChunkManager* map, int x, int y) override;
	};

	/** The number of a level that a mod names. Throws an `IOException` if there is none. */
	static int findLevel(String name);
	static void add(Feature* feature);
	static void add(Structure* structure);
	static void add(String fullName, GroundBiome* biome);
	/** Forgets everything that was added. */
	static void removeMods();

	/** Adds to a chunk that was just created. Any thread can call it. */
	static void decorate(ChunkManager* map, int chunkX, int chunkY, int level, int64_t seed);
	/** Puts the furniture and the creatures of the structures into the level, when a chunk becomes a part of it. */
	static void furnish(Level* level, ChunkManager::Chunk* chunk);
};

} // namespace minicraft
