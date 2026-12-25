#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/screen/ChunkWaitDisplay.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** What mods add to land that is created: veins, structures and biomes. */

namespace {

constexpr int S = ChunkManager::CHUNK_SIZE;
constexpr int64_t SEED = 77;

fs::path modFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods/land"; }

void write(const std::string& name, const std::string& content) {
	fs::create_directories((modFolder() / name).parent_path());
	std::ofstream(modFolder() / name, std::ios::binary) << content;
}

/** Starts with a mod that has the tile "ore" and the creature "guard". */
void start() {
	test::createWorld(u"Land"_s);
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
	fs::remove_all(modFolder().parent_path());
	write("mod.json", R"({"api": 4, "id": "land", "name": "Land", "version": "1"})");
	write("tiles.json", R"([{"name": "ore"}])");
	write("creatures.json", R"([{"name": "guard", "health": 5}])");
	fs::create_directories(modFolder() / "textures/tile");
	fs::create_directories(modFolder() / "textures/creature");
	const fs::path textures = fs::path(TEST_EXAMPLE_MOD) / "textures";
	fs::copy_file(textures / "tile/ruby lamp.png", modFolder() / "textures/tile/ore.png");
	fs::copy_file(textures / "creature/ruby imp.png", modFolder() / "textures/creature/guard.png");
	LevelGen::fixedTileSeed = Long(int64_t(99));
}

void stop() {
	fs::remove_all(modFolder().parent_path());
	ContentMods::reloadAll();
	LevelGen::fixedTileSeed = Long();
}

void load() {
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
}

std::string errorWith(const std::string& file, const std::string& content) {
	write(file, content);
	ContentMods::reloadAll();
	fs::remove(modFolder() / file);
	return ContentMods::getAll()->get(0)->error.toUtf8();
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

Tile* tileAt(ChunkManager::Chunk* chunk, int x, int y) { return Tiles::get(chunk->ids[x + y * S]); }

int count(ChunkManager::Chunk* chunk, const String& tile) {
	int found = 0;
	for (int i = 0; i < S * S; i++) found += Tiles::get(chunk->ids[i]) == Tiles::get(tile);
	return found;
}

std::string land(ChunkManager::Chunk* chunk) {
	std::string names;
	for (int i = 0; i < S * S; i++) names += Tiles::get(chunk->ids[i])->name.toUtf8() + ":" + std::to_string(chunk->data[i]) + "\n";
	return names;
}

/** Loads everything around a place of a level that no player is in. */
void loadArea(Level* level, int x, int y) {
	for (int i = 0; i < 20000 && !level->isAreaReady(x, y); i++) {
		level->loadChunksAround(x, y);
		Thread::sleep(1);
	}
	CHECK(level->isAreaReady(x, y));
}

} // namespace

TEST(veins_of_mods_replace_only_what_they_name) {
	start();
	ContentMods::reloadAll();
	ChunkManager::Chunk* before = LevelGen::createChunk(3, -2, LevelGen::IRON_LEVEL, SEED);
	write("features.json", R"([{"name": "vein", "tile": "ore", "levels": ["iron"], "replaces": ["rock"], "amount": 5, "size": 8}])");
	load();
	ChunkManager::Chunk* after = LevelGen::createChunk(3, -2, LevelGen::IRON_LEVEL, SEED);
	CHECK(count(after, u"land/ore"_s) >= 5);
	CHECK(count(after, u"land/ore"_s) <= 40);
	int changed = 0;
	for (int i = 0; i < S * S; i++) {
		if (after->ids[i] == before->ids[i]) continue;
		changed++;
		CHECK_EQUAL(Tiles::get(before->ids[i]), Tiles::get(u"rock"_s));
		CHECK_EQUAL(Tiles::get(after->ids[i]), Tiles::get(u"land/ore"_s));
		CHECK_EQUAL(int(after->data[i]), 0);
	}
	CHECK_EQUAL(changed, count(after, u"land/ore"_s));
	CHECK_EQUAL(count(LevelGen::createChunk(3, -2, LevelGen::GOLD_LEVEL, SEED), u"land/ore"_s), 0);
	CHECK_EQUAL(land(LevelGen::createChunk(3, -2, LevelGen::IRON_LEVEL, SEED)), land(after)); // The same seed, the same land
	CHECK(land(LevelGen::createChunk(4, -2, LevelGen::IRON_LEVEL, SEED)) != land(after));
	stop();
}

TEST(structures_of_mods_are_whole_and_keep_stairs) {
	start();
	ContentMods::reloadAll();
	auto* before = new ArrayList<ChunkManager::Chunk*>();
	for (int i = 0; i < 12; i++) before->add(LevelGen::createChunk(i, 1, LevelGen::SURFACE_LEVEL, SEED));
	write("structures.json", R"([{"name": "hut", "levels": ["surface"], "chance": 100, "tiles": {"#": "ore", ".": "Stone Bricks"},
		"rows": ["#####", "#...#", "## ##"]}])");
	load();
	int structures = 0;
	for (int i = 0; i < 12; i++) {
		ChunkManager::Chunk* chunk = LevelGen::createChunk(i, 1, LevelGen::SURFACE_LEVEL, SEED);
		CHECK_EQUAL(count(chunk, u"Stairs Down"_s), count(before->get(i), u"Stairs Down"_s));
		const int walls = count(chunk, u"land/ore"_s);
		structures += walls / 11;
		CHECK_EQUAL(walls % 11, 0); // 5 + 2 + 4
		CHECK_EQUAL(count(chunk, u"Stone Bricks"_s), walls / 11 * 3);
	}
	CHECK(structures >= 10);
	CHECK(structures <= 12);
	stop();
}

TEST(structures_of_mods_stand_only_on_what_they_name) {
	start();
	ContentMods::reloadAll();
	auto* before = new ArrayList<ChunkManager::Chunk*>();
	for (int i = 0; i < 20; i++) before->add(LevelGen::createChunk(i, 5, LevelGen::SURFACE_LEVEL, SEED));
	write("structures.json", R"([{"name": "pole", "levels": ["surface"], "chance": 100, "on": ["sand"], "tiles": {"#": "ore"}, "rows": ["##", "##"]}])");
	load();
	int found = 0;
	for (int i = 0; i < 20; i++) {
		ChunkManager::Chunk* chunk = LevelGen::createChunk(i, 5, LevelGen::SURFACE_LEVEL, SEED);
		for (int place = 0; place < S * S; place++) {
			if (Tiles::get(chunk->ids[place]) != Tiles::get(u"land/ore"_s)) continue;
			found++;
			CHECK_EQUAL(Tiles::get(before->get(i)->ids[place]), Tiles::get(u"sand"_s));
		}
	}
	CHECK(found > 0);
	stop();
}

TEST(structures_of_mods_have_chests_furniture_and_creatures) {
	start();
	write("structures.json", R"([{"name": "vault", "levels": ["surface"], "chance": 100, "tiles": {"#": "ore"}, "rows": ["#C#", "LG#"], "objects": {
		"C": {"tile": "Stone Bricks", "chest": [{"item": "Gem", "min": 3, "max": 3}, {"item": "Wood Sword"}]},
		"L": {"tile": "Stone Bricks", "furniture": "Lantern"}, "G": {"tile": "Stone Bricks", "creature": "guard"}}}])");
	load();
	auto* sky = new Level(128, 128, int64_t(3), LevelGen::SKY_LEVEL, nullptr, false);
	auto* surface = new Level(128, 128, int64_t(4), LevelGen::SURFACE_LEVEL, sky, false);
	loadArea(surface, 500, 500);
	int chests = 0, lanterns = 0, guards = 0;
	for (Entity* entity : surface->getEntitiesToSave()) {
		if (instanceOf<Chest>(entity)) {
			chests++;
			CHECK_EQUAL(surface->getTile(entity->x >> 4, entity->y >> 4), Tiles::get(u"Stone Bricks"_s));
			CHECK_EQUAL(surface->getTile((entity->x >> 4) - 1, entity->y >> 4), Tiles::get(u"land/ore"_s));
			Inventory* inventory = cast<Chest>(entity)->getInventory();
			CHECK_EQUAL(inventory->count(Items::get(u"Gem"_s)), 3);
			CHECK_EQUAL(inventory->count(Items::get(u"Wood Sword"_s)), 1);
		}
		lanterns += instanceOf<Lantern>(entity);
		guards += instanceOf<ModCreature>(entity);
	}
	CHECK(chests >= 3);
	CHECK_EQUAL(lanterns, chests);
	CHECK_EQUAL(guards, chests);
	stop();
}

TEST(biomes_of_mods_take_part_of_the_surface) {
	start();
	ContentMods::reloadAll();
	ChunkManager::Chunk* before = LevelGen::createChunk(0, 0, LevelGen::SURFACE_LEVEL, SEED);
	write("biomes.json", R"([{"name": "red field", "temperature": 20, "humidity": 10, "ground": "Stone Bricks",
		"parts": [{"tile": "ore", "percent": 25, "patches": "medium"}, {"tile": "tree", "percent": 10}]}])");
	write("features.json", R"([{"name": "mark", "tile": "cactus", "levels": ["surface"], "biomes": ["red field"], "replaces": ["Stone Bricks", "grass"], "amount": 20, "size": 1}])");
	load();
	int ground = 0, ore = 0, trees = 0, others = 0;
	for (int x = 0; x < 100; x += 5) {
		for (int y = 0; y < 20; y += 5) {
			ChunkManager::Chunk* chunk = LevelGen::createChunk(x, y, LevelGen::SURFACE_LEVEL, SEED);
			const int here = count(chunk, u"Stone Bricks"_s);
			ground += here;
			ore += count(chunk, u"land/ore"_s);
			if (here > S * S / 2) trees += count(chunk, u"tree"_s);
			others += count(chunk, u"water"_s) + count(chunk, u"grass"_s);
		}
	}
	CHECK(ground > 1000);
	CHECK(others > 1000);
	const double share = double(ore) / (ore + ground);
	std::printf("  ground %d, ore %d, trees %d, others %d\n", ground, ore, trees, others);
	CHECK(share > 0.15);
	CHECK(share < 0.40);
	CHECK(trees > 0);
	fs::remove(modFolder() / "biomes.json");
	fs::remove(modFolder() / "features.json");
	load(); // The biome is gone again.
	CHECK_EQUAL(land(LevelGen::createChunk(0, 0, LevelGen::SURFACE_LEVEL, SEED)), land(before));
	stop();
}

TEST(wrong_land_of_mods_is_refused) {
	start();
	CHECK(contains(errorWith("features.json", R"([{"name": "a", "tile": "nothing", "levels": ["iron"], "replaces": ["rock"]}])"), "nothing"));
	CHECK(contains(errorWith("features.json", R"([{"name": "a", "tile": "ore", "levels": ["moon"], "replaces": ["rock"]}])"), "moon"));
	CHECK(contains(errorWith("features.json", R"([{"name": "a", "tile": "ore", "levels": ["iron"], "replaces": []}])"), "replaces"));
	CHECK(contains(errorWith("features.json", R"([{"name": "a", "tile": "ore", "levels": ["iron"], "replaces": ["Stairs Down"]}])"), "Stairs"));
	CHECK(contains(errorWith("features.json", R"([{"name": "a", "tile": "Stairs Up", "levels": ["iron"], "replaces": ["rock"]}])"), "Stairs"));
	CHECK(contains(errorWith("features.json", R"([{"name": "a", "tile": "ore", "levels": ["surface"], "biomes": ["moon"], "replaces": ["rock"]}])"), "moon"));
	CHECK(contains(errorWith("structures.json", R"([{"name": "a", "levels": ["iron"], "chance": 5, "tiles": {}, "rows": ["#"]}])"), "#"));
	CHECK(contains(errorWith("structures.json", R"([{"name": "a", "levels": ["iron"], "chance": 5, "tiles": {"#": "ore"}, "rows": ["##", "#"]}])"), "rows"));
	CHECK(contains(errorWith("structures.json", R"([{"name": "a", "levels": ["iron"], "chance": 5, "tiles": {"#": "ore"}, "rows": ["#################################"]}])"), "32"));
	CHECK(contains(errorWith("structures.json", R"([{"name": "a", "levels": ["iron"], "chance": 5, "objects": {"C": {"tile": "ore", "furniture": "Gem"}}, "rows": ["C"]}])"), "Gem"));
	CHECK(contains(errorWith("biomes.json", R"([{"name": "a", "ground": "ore", "parts": [{"tile": "tree", "percent": 60}, {"tile": "sand", "percent": 60}]}])"), "100"));
	stop();
}

TEST(example_mod_adds_to_new_land) {
	start();
	fs::remove_all(modFolder());
	fs::copy(TEST_EXAMPLE_MOD, modFolder().parent_path() / "example", fs::copy_options::recursive);
	load();
	int ore = 0, blooms = 0, lamps = 0;
	for (int x = 0; x < 60; x++) {
		ore += count(LevelGen::createChunk(x, 0, LevelGen::GEM_LEVEL, SEED), u"example/ruby ore"_s);
		ChunkManager::Chunk* chunk = LevelGen::createChunk(x * 3, 7, LevelGen::SURFACE_LEVEL, SEED);
		blooms += count(chunk, u"example/ruby bloom"_s);
		lamps += count(chunk, u"example/ruby lamp"_s);
	}
	std::printf("  ore %d, blooms %d, lamps %d in 60 chunks\n", ore, blooms, lamps);
	CHECK(ore > 60);
	CHECK(blooms > 0);
	CHECK(lamps > 0);
	stop();
}
