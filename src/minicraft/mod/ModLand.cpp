#include "minicraft/mod/ModLand.h"

#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/item/FurnitureItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/biome/Biomes.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/JsonReader.h"

namespace minicraft {

static constexpr int S = ChunkManager::CHUNK_SIZE;

static ArrayList<ModLand::Feature*>* features = nullptr;
static ArrayList<ModLand::Structure*>* structures = nullptr;
static ArrayList<String>* biomes = nullptr;

static bool isStairs(String tile) {
	return tile.equalsIgnoreCase(u"Stairs Up"_s) || tile.equalsIgnoreCase(u"Stairs Down"_s);
}

/** A tile that a mod may put into the land or take out of it. The stairs belong to the game, because they connect the levels. */
static String readTile(String name, ContentMod* mod) {
	String tile = mod->findTile(name);
	if (isStairs(tile)) {
		throw new IOException(u"Stairs cannot be used, because the game connects the levels with them"_s);
	}
	return tile;
}

static Array<String> readTiles(JsonReader* entry, String field, ContentMod* mod) {
	JSONArray* list = entry->getArray(field, 50);
	Array<String> tiles(list->length());
	for (int i = 0; i < list->length(); i++) {
		tiles[i] = readTile(list->getString(i), mod);
	}
	return tiles;
}

int ModLand::findLevel(String name) {
	Array<String> names {u"dungeon"_s, u"gem"_s, u"gold"_s, u"iron"_s, u"surface"_s, u"sky"_s};
	for (int i = 0; i < names.length; i++) {
		if (names[i].equals(name)) {
			return LevelGen::DUNGEON_LEVEL + i;
		}
	}
	throw new IOException(u"There is no level \""_s + name + u"\". Use sky, surface, iron, gold, gem or dungeon"_s);
}

static ModLand::Place readPlace(JsonReader* entry, ContentMod* mod) {
	ModLand::Place place;
	JSONArray *levels = entry->getArray(u"levels"_s, 6), *names = entry->getArray(u"biomes"_s, 20);
	for (int i = 0; i < levels->length(); i++) {
		place.levels[ModLand::findLevel(levels->getString(i)) - LevelGen::DUNGEON_LEVEL] = true;
	}
	if (levels->length() == 0) {
		throw new IOException(u"\"levels\" has to name at least one level"_s);
	}
	place.biomes = newArray<String>(names->length());
	for (int i = 0; i < names->length(); i++) {
		place.biomes[i] = mod->findBiome(names->getString(i));
	}
	return place;
}

ModLand::Feature* ModLand::Feature::read(JsonReader* entry, String fullName, ContentMod* mod) {
	auto* feature = new Feature();
	feature->name = fullName;
	feature->place = readPlace(entry, mod);
	feature->tile = readTile(entry->getText(u"tile"_s, 100), mod);
	feature->replaces = readTiles(entry, u"replaces"_s, mod);
	if (feature->replaces.length == 0) {
		throw new IOException(u"\"replaces\" has to name at least one tile"_s);
	}
	feature->chance = entry->getInt(u"chance"_s, 1, 100, 100);
	feature->amount = entry->getInt(u"amount"_s, 1, 100, 1);
	feature->size = entry->getInt(u"size"_s, 1, 100, 1);
	entry->finish();
	return feature;
}

static ModLand::Extra* readExtra(JsonReader* entry, ContentMod* mod) {
	auto* extra = new ModLand::Extra();
	extra->tile = readTile(entry->getText(u"tile"_s, 100), mod);
	if (entry->has(u"chest"_s) + entry->has(u"furniture"_s) + entry->has(u"creature"_s) != 1) {
		throw new IOException(u"An object needs one of \"chest\", \"furniture\" and \"creature\""_s);
	}
	if (entry->has(u"chest"_s)) {
		extra->isChest = true;
		extra->loot = mod->readDrops(entry, u"chest"_s);
	} else if (entry->has(u"furniture"_s)) {
		String name = entry->getText(u"furniture"_s, 100);
		Item* item = Items::contains(name) ? Items::get(name) : nullptr;
		if (item == nullptr || !instanceOf<FurnitureItem>(item)) {
			throw new IOException(u"There is no furniture \""_s + name + u"\" in the game"_s);
		}
		extra->furniture = cast<FurnitureItem>(item)->furniture;
	} else {
		extra->creature = mod->findCreature(entry->getText(u"creature"_s, 100));
	}
	entry->finish();
	return extra;
}

ModLand::Structure* ModLand::Structure::read(JsonReader* entry, String fullName, ContentMod* mod) {
	auto* structure = new Structure();
	structure->name = fullName;
	structure->place = readPlace(entry, mod);
	structure->chance = entry->getInt(u"chance"_s, 1, 100);
	structure->on = readTiles(entry, u"on"_s, mod);
	auto* tiles = new HashMap<String, String>();
	auto* objects = new HashMap<String, Extra*>();
	auto readKeys = [&](String field, auto readValue) {
		if (!entry->has(field)) {
			return;
		}
		JSONObject* values = entry->getObject(field);
		for (String key : (new JsonReader(values))->getKeys()) {
			if (key.length() != 1 || key.equals(u" "_s) || tiles->containsKey(key)) {
				throw new IOException(u"\""_s + key + u"\" in \""_s + field + u"\" has to be one character that nothing else uses, and no space"_s);
			}
			readValue(key, values);
		}
	};
	readKeys(u"tiles"_s, [&](String key, JSONObject* values) { tiles->put(key, readTile(values->getString(key), mod)); });
	readKeys(u"objects"_s, [&](String key, JSONObject* values) {
		Extra* extra = readExtra(new JsonReader(values->getJSONObject(key)), mod);
		objects->put(key, extra);
		tiles->put(key, extra->tile);
	});

	JSONArray* rows = entry->getArray(u"rows"_s, MAX_STRUCTURE_SIZE);
	structure->height = rows->length();
	structure->width = rows->length() == 0 ? 0 : rows->getString(0).length();
	if (structure->width < 1 || structure->width > MAX_STRUCTURE_SIZE) {
		throw new IOException(u"\"rows\" needs 1 to "_s + MAX_STRUCTURE_SIZE + u" texts with 1 to "_s + MAX_STRUCTURE_SIZE + u" characters"_s);
	}
	structure->tiles = newArray<String>(structure->width * structure->height);
	for (int y = 0; y < structure->height; y++) {
		String row = rows->getString(y);
		if (row.length() != structure->width) {
			throw new IOException(u"All \"rows\" have to be equally long"_s);
		}
		for (int x = 0; x < structure->width; x++) {
			String key = row.substring(x, x + 1);
			if (key.equals(u" "_s)) {
				continue;
			}
			if (!tiles->containsKey(key)) {
				throw new IOException(u"\""_s + key + u"\" of \"rows\" is neither in \"tiles\" nor in \"objects\""_s);
			}
			structure->tiles[x + y * structure->width] = tiles->get(key);
			if (Extra* model = objects->get(key); model != nullptr) {
				auto* extra = new Extra(*model);
				extra->x = x;
				extra->y = y;
				structure->extras->add(extra);
			}
		}
	}
	entry->finish();
	return structure;
}

ModLand::GroundBiome* ModLand::GroundBiome::read(JsonReader* entry, ContentMod* mod) {
	auto percent = [&](String field, int min, int max, int fallback) { return static_cast<float>(entry->getInt(field, min, max, fallback)) / 100; };
	const float temperature = percent(u"temperature"_s, -100, 100, 0), height = percent(u"height"_s, -100, 100, 0);
	const float humidity = percent(u"humidity"_s, -100, 100, 0), share = percent(u"share"_s, 1, 300, 100);
	auto* biome = new GroundBiome(temperature, height, humidity, share);
	biome->ground = readTile(entry->getText(u"ground"_s, 100), mod);
	JSONArray* parts = entry->getArray(u"parts"_s, MAX_PARTS);
	biome->parts = newArray<Part>(parts->length());
	int sum = 0;
	for (int i = 0; i < parts->length(); i++) {
		auto* reader = new JsonReader(parts->getJSONObject(i));
		Part& part = biome->parts[i];
		part.tile = readTile(reader->getText(u"tile"_s, 100), mod);
		part.percent = reader->getInt(u"percent"_s, 1, 100);
		String patches = reader->getText(u"patches"_s, 10, u"none"_s);
		part.scale = patches.equals(u"none"_s) ? 1 : patches.equals(u"small"_s) ? 8 : patches.equals(u"medium"_s) ? 16 : patches.equals(u"large"_s) ? 32 : 0;
		if (part.scale == 0) {
			throw new IOException(u"\"patches\" has to be none, small, medium or large"_s);
		}
		reader->finish();
		sum += part.percent;

		// The noise that so many percent of the places have, measured in steps of 10 percent
		static constexpr double STEPS[] = {1, 0.53, 0.36, 0.23, 0.11, 0, -0.11, -0.23, -0.36, -0.53, -1, -1};
		const int step = part.percent / 10;
		part.from = STEPS[step] + (STEPS[step + 1] - STEPS[step]) * (part.percent % 10) / 10;
		if (part.percent < 10) { // The last ones are rarer than a line would say.
			part.from = 0.53 + 0.35 * Math::pow(1 - part.percent / 10.0, 1.5);
		}
	}
	if (sum > 100) {
		throw new IOException(u"All \"parts\" together have more than 100 percent"_s);
	}
	entry->finish();
	return biome;
}

void ModLand::GroundBiome::generate(ChunkManager* map, int x, int y) {
	LevelNoise* noise = map->getTileNoise(x, y);
	String tile = ground;
	for (int i = 0; i < parts.length; i++) {
		const Part& part = parts[i];
		const int layer = i % 7; // The last three of the ten layers decide where the biomes are.
		const double value = part.scale == 1	? noise->getTileNoise(x, y, layer)
							 : part.scale == 8	? noise->getScale8Noise(x, y, layer)
							 : part.scale == 16 ? noise->getScale16Noise(x, y, layer)
												: noise->getScale32Noise(x, y, layer);
		if (value > part.from) {
			tile = part.tile;
			break;
		}
	}
	Tile* found = Tiles::get(tile);
	map->setTile(x, y, found, found->getDefaultData());
}

template<class T> static void addTo(ArrayList<T>*& list, T value) {
	if (list == nullptr) {
		list = new ArrayList<T>();
	}
	list->add(value);
}

void ModLand::add(Feature* feature) {
	addTo(features, feature);
}

void ModLand::add(Structure* structure) {
	addTo(structures, structure);
}

void ModLand::add(String fullName, GroundBiome* biome) {
	addTo(biomes, fullName);
	Biomes::getLayerBiomes(LevelGen::SURFACE_LEVEL)->addBiome(fullName, biome);
}

void ModLand::removeMods() {
	if (biomes != nullptr) {
		for (String biome : *biomes) {
			Biomes::getLayerBiomes(LevelGen::SURFACE_LEVEL)->removeBiome(biome);
		}
	}
	features = nullptr;
	structures = nullptr;
	biomes = nullptr;
}

/** Random numbers that only depend on the arguments. */
static Random* randomOf(int64_t seed, String name, int x, int y, int level) {
	uint64_t mixed = static_cast<uint64_t>(seed);
	for (int64_t part : {int64_t(name.hashCode()), int64_t(x), int64_t(y), int64_t(level)}) {
		mixed = (mixed ^ static_cast<uint64_t>(part)) * 0x9E3779B97F4A7C15ULL;
		mixed ^= mixed >> 32;
	}
	return new Random(static_cast<int64_t>(mixed));
}

static Array<Tile*> findAll(const Array<String>& names) {
	Array<Tile*> tiles = newArray<Tile*>(names.length);
	for (int i = 0; i < names.length; i++) {
		tiles[i] = names[i] == nullptr ? nullptr : Tiles::get(names[i]);
	}
	return tiles;
}

static bool containsTile(const Array<Tile*>& tiles, Tile* tile) {
	for (Tile* other : tiles) {
		if (other == tile) {
			return true;
		}
	}
	return false;
}

/** Whether the biome of a place is one of the wanted ones. */
static bool isInBiome(const ModLand::Place& place, ChunkManager* map, int x, int y, int level) {
	if (place.biomes.length == 0) {
		return true;
	}
	Biomes::BiomeCollection* all = Biomes::getLayerBiomes(level);
	Biome* here = all->getClosestBiome(map->getTileNoise(x, y), x, y);
	for (String name : place.biomes) {
		if (all->getBiome(name) == here) {
			return true;
		}
	}
	return false;
}

static void put(ModLand::Feature* feature, ChunkManager* map, int chunkX, int chunkY, int level, Random* random) {
	Tile* tile = Tiles::get(feature->tile);
	Array<Tile*> replaces = findAll(feature->replaces);
	for (int i = 0; i < feature->amount; i++) {
		int x = random->nextInt(S), y = random->nextInt(S);
		if (!isInBiome(feature->place, map, chunkX * S + x, chunkY * S + y, level)) {
			continue;
		}
		for (int step = 0; step < feature->size; step++) { // A walk that stays in the chunk
			const int tileX = chunkX * S + x, tileY = chunkY * S + y;
			if (containsTile(replaces, map->getTile(tileX, tileY))) {
				map->setTile(tileX, tileY, tile, tile->getDefaultData());
			}
			const int direction = random->nextInt(4);
			x = Math::max(0, Math::min(S - 1, x + (direction == 0) - (direction == 1)));
			y = Math::max(0, Math::min(S - 1, y + (direction == 2) - (direction == 3)));
		}
	}
}

static void put(ModLand::Structure* structure, ChunkManager* map, int chunkX, int chunkY, int level, Random* random) {
	Array<Tile*> tiles = findAll(structure->tiles), on = findAll(structure->on);
	Array<Tile*> holes {Tiles::get(u"water"_s), Tiles::get(u"lava"_s), Tiles::get(u"Infinite Fall"_s)};
	Array<Tile*> stairs {Tiles::get(u"Stairs Down"_s), Tiles::get(u"Stairs Up"_s)};
	for (int attempt = 0; attempt < 30; attempt++) {
		const int left = chunkX * S + random->nextInt(S - structure->width + 1), top = chunkY * S + random->nextInt(S - structure->height + 1);
		bool fits = isInBiome(structure->place, map, left + structure->width / 2, top + structure->height / 2, level);
		for (int i = 0; i < tiles.length && fits; i++) {
			Tile* before = map->getTile(left + i % structure->width, top + i / structure->width);
			fits = tiles[i] == nullptr || (!containsTile(stairs, before) && (on.length == 0 ? !containsTile(holes, before) : containsTile(on, before)));
		}
		if (!fits) {
			continue;
		}
		for (int i = 0; i < tiles.length; i++) {
			if (tiles[i] != nullptr) {
				map->setTile(left + i % structure->width, top + i / structure->width, tiles[i], tiles[i]->getDefaultData());
			}
		}
		ChunkManager::Chunk* chunk = map->getChunk(chunkX, chunkY);
		for (ModLand::Extra* model : *structure->extras) {
			auto* extra = new ModLand::Extra(*model);
			extra->x += left;
			extra->y += top;
			extra->seed = random->nextLong();
			if (chunk->extras == nullptr) {
				chunk->extras = new ArrayList<Object*>();
			}
			chunk->extras->add(extra);
		}
		return;
	}
}

void ModLand::decorate(ChunkManager* map, int chunkX, int chunkY, int level, int64_t seed) {
	auto putAll = [&](auto* list) {
		if (list == nullptr) {
			return;
		}
		for (auto* thing : *list) {
			Random* random = randomOf(seed, thing->name, chunkX, chunkY, level);
			if (thing->place.levels[level - LevelGen::DUNGEON_LEVEL] && random->nextInt(100) < thing->chance) {
				put(thing, map, chunkX, chunkY, level, random);
			}
		}
	};
	putAll(features);
	putAll(structures); // Last, so that nothing grows through their walls
}

void ModLand::furnish(Level* level, ChunkManager::Chunk* chunk) {
	if (chunk->extras == nullptr) {
		return;
	}
	for (Object* object : *chunk->extras) {
		auto* extra = cast<Extra>(object);
		if (level->getTile(extra->x, extra->y) != Tiles::get(extra->tile)) {
			continue; // A structure of the game or another mod is there now.
		}
		Entity* entity = nullptr;
		if (extra->isChest) {
			auto* chest = new Chest();
			auto* random = new Random(extra->seed);
			for (const ModTile::Drop& drop : extra->loot) {
				int amount = drop.min + random->nextInt(drop.max - drop.min + 1);
				Item* item = Items::get(drop.item);
				if (instanceOf<StackableItem>(item)) {
					cast<StackableItem>(item)->count = amount;
					amount = Math::min(amount, 1);
				}
				for (int i = 0; i < amount; i++) {
					chest->getInventory()->add(item->copy());
				}
			}
			entity = chest;
		} else if (extra->furniture != nullptr) {
			entity = extra->furniture->copy();
		} else {
			entity = new ModCreature(extra->creature);
		}
		level->add(entity, extra->x, extra->y, true);
	}
	chunk->extras = nullptr;
}

} // namespace minicraft
