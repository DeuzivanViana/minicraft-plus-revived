#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/MissingItem.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/MissingTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentName.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** What happens to a world when the mods that it was played with are gone. */

static fs::path fileOf(const String& world, const std::string& name) {
	return fs::path(test::worldFolder(world).toUtf8()) / (name + ".miniplussave");
}

static std::vector<std::string> readFields(const fs::path& path) {
	std::ifstream file(path, std::ios::binary);
	std::vector<std::string> fields;
	for (std::string field; std::getline(file, field, ',');) fields.push_back(field);
	return fields;
}

static void writeFields(const fs::path& path, const std::vector<std::string>& fields) {
	std::ofstream file(path, std::ios::binary);
	for (const auto& field : fields) file << field << ',';
}

static bool hasField(const fs::path& path, const std::string& field) {
	auto fields = readFields(path);
	return std::find(fields.begin(), fields.end(), field) != fields.end();
}

static void save(const String& name) {
	new Save(name);
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
}

/** Creates a saved world with the generated chunk 0, 0 on the surface. */
static void createSavedWorld(const String& name) {
	test::createWorld(name);
	Level* level = Game::levels[3];
	test::tickUntil([&] {
		level->loadChunksAround(0, 0);
		return level->isGenerated(5, 5);
	});
	save(name);
}

static constexpr int PLACE = 5 * ChunkManager::CHUNK_SIZE + 6; // The tile 5, 6 in the files of a chunk

TEST(mod_names_are_told_apart) {
	for (const String& name : {u"calamity/aerite ore"_s, u"CALAMITY/AERITE ORE"_s, u"my-mod2/x"_s}) CHECK(ContentName::isFromMod(name));
	for (const String& name : {u""_s, u"Grass"_s, u"/x"_s, u"x/"_s, u"a/b/c"_s, u"a/b_1"_s, u"a/b:c"_s, u"a/b;c"_s, u"a/b,c"_s, u"a/[b"_s, u"a/\u00e7"_s})
		CHECK(!ContentName::isFromMod(name));
	String longName = u"a/"_s;
	while (longName.length() < ContentName::MAX_LENGTH) longName = longName + u"x"_s;
	CHECK(ContentName::isFromMod(longName));
	CHECK(!ContentName::isFromMod(longName + u"x"_s));
	for (Item* item : *Items::getAll()) CHECK(!item->getName().contains(u"/"_s));
	for (Tile* tile : *Tiles::getAll()->values()) CHECK(!tile->name.contains(u"/"_s));
}

TEST(missing_tiles_survive_loading) {
	createSavedWorld(u"tiles"_s);
	fs::path tiles = fileOf(u"tiles"_s, "Level3/t.0.0"), data = fileOf(u"tiles"_s, "Level3/d.0.0");
	auto names = readFields(tiles), values = readFields(data);
	names[PLACE] = "CALAMITY/AERITE ORE";
	values[PLACE] = "37";
	writeFields(tiles, names);
	writeFields(data, values);
	for (int i = 0; i < 2; i++) {
		test::loadWorld(u"tiles"_s);
		Level* level = Game::levels[3];
		CHECK_EQUAL(level->getTile(5, 6)->name, u"CALAMITY/AERITE ORE"_s);
		CHECK_EQUAL(level->getData(5, 6), 37);
		CHECK(!level->getTile(5, 6)->mayPass(level, 5, 6, Game::player));
		level->getTile(5, 6)->hurt(level, 5, 6, 1000);
		level->chunkManager->getChunk(0, 0)->changed = true;
		save(u"tiles"_s);
		CHECK_EQUAL(readFields(tiles)[PLACE], std::string("CALAMITY/AERITE ORE"));
		CHECK_EQUAL(readFields(data)[PLACE], std::string("37"));
	}
}

TEST(unknown_vanilla_tiles_become_grass) {
	createSavedWorld(u"damaged"_s);
	fs::path tiles = fileOf(u"damaged"_s, "Level3/t.0.0");
	auto names = readFields(tiles);
	names[PLACE] = "NO SUCH TILE";
	writeFields(tiles, names);
	test::loadWorld(u"damaged"_s);
	CHECK_EQUAL(Game::levels[3]->getTile(5, 6)->name, u"GRASS"_s);
}

TEST(too_many_missing_tiles_are_refused) {
	createSavedWorld(u"many"_s);
	Game::levels[3]->loadChunksAround(0, 0);
	test::tickUntil([] { return Game::levels[3]->isGenerated(-5, 5); });
	save(u"many"_s);
	int number = 0;
	for (const char* chunk : {"Level3/t.0.0", "Level3/t.-1.0"}) {
		auto names = readFields(fileOf(u"many"_s, chunk));
		for (auto& name : names) name = "BIG/" + std::to_string(number++);
		writeFields(fileOf(u"many"_s, chunk), names);
	}
	bool refused = false;
	try {
		test::loadWorld(u"many"_s);
	} catch (RuntimeException*) { // Is shown as a message by the loading display
		refused = true;
	}
	CHECK(refused);
}

TEST(missing_items_survive_loading) {
	createSavedWorld(u"items"_s);
	const std::vector<std::string> items {"calamity/Blade_50", "calamity/Blade_30", "calamity/Totem of Wind", "calamity/Bar_7"};
	writeFields(fileOf(u"items"_s, "Inventory"), items);
	writeFields(fileOf(u"items"_s, "Entities"), {"Chest[40:56:calamity/Blade_50:calamity/Blade_30:Apple_2:3]"});
	for (int i = 0; i < 2; i++) {
		test::loadWorld(u"items"_s);
		CHECK_EQUAL(Game::player->getInventory()->invSize(), 4);
		save(u"items"_s);
		CHECK(readFields(fileOf(u"items"_s, "Inventory")) == items);
		CHECK(hasField(fileOf(u"items"_s, "Entities"), "Chest[40:56:calamity/Blade_50:calamity/Blade_30:Apple_2:3]"));
	}
}

TEST(missing_armor_moves_to_inventory) {
	createSavedWorld(u"armor"_s);
	fs::path file = fileOf(u"armor"_s, "Player");
	auto fields = readFields(file);
	fields[7] = "80";
	fields[9] = "calamity/Aerite Armor";
	writeFields(file, fields);
	writeFields(fileOf(u"armor"_s, "Inventory"), {});
	test::loadWorld(u"armor"_s);
	CHECK(Game::player->curArmor == nullptr);
	CHECK_EQUAL(Game::player->armor, 0);
	CHECK_EQUAL(Game::player->getInventory()->invSize(), 1);
	CHECK_EQUAL(Game::player->getInventory()->get(0)->getData(), u"calamity/Aerite Armor"_s);
}

TEST(missing_entities_survive_loading) {
	createSavedWorld(u"entities"_s);
	const std::vector<std::string> entities {"calamity/Desert Scourge[10:20:500:2:3]", "calamity/red Bed[30:20:1]", "Spawner[50:60:calamity/Crab:2:3]"};
	writeFields(fileOf(u"entities"_s, "Entities"), entities);
	for (int i = 0; i < 2; i++) {
		test::loadWorld(u"entities"_s);
		save(u"entities"_s);
		for (const auto& entity : entities) CHECK(hasField(fileOf(u"entities"_s, "Entities"), entity));
	}
}

template<class F> static bool isRefused(F action) {
	try {
		action();
	} catch (IllegalArgumentException*) {
		return true;
	}
	return false;
}

TEST(registries_refuse_repeated_and_invalid_names) {
	Items::add(new MissingItem(u"test/thing"_s));
	Tiles::add(new MissingTile(u"test/block"_s));
	CHECK_EQUAL(Tiles::get(Tiles::get(u"Test/Block"_s)->id)->name, u"TEST/BLOCK"_s);
	for (const String& name : {u"Test/Thing"_s, u"thing"_s, u"apple"_s}) CHECK(isRefused([&] { Items::add(new MissingItem(name)); }));
	for (const String& name : {u"Test/Block"_s, u"block"_s, u"grass"_s}) CHECK(isRefused([&] { Tiles::add(new MissingTile(name)); }));
	auto* factory = lambda<Function<Integer, Entity*>>([](Integer) -> Entity* { return new Pig(); });
	EntityRegistry::add(u"test/creature"_s, factory);
	for (const String& name : {u"test/creature"_s, u"Cow"_s, u"test/a_b"_s}) CHECK(isRefused([&] { EntityRegistry::add(name, factory); }));
	CHECK(instanceOf<Pig>(EntityRegistry::create(u"test/creature"_s, 1)));
	CHECK(EntityRegistry::create(u"test/other"_s, 1) == nullptr);
}
