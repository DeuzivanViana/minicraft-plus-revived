#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "platform/Platform.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

static void saveWorld(const String& name) {
	test::createWorld(name);
	new Save(name);
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
}

static fs::path writeFile(const std::string& name, const std::string& content) {
	fs::path path = fs::path(test::temporaryFolder().toUtf8()) / name;
	std::ofstream(path, std::ios::binary) << content;
	return path;
}

static File* toFile(const fs::path& path) { return new File(String::fromUtf8(path.string())); }

TEST(deleting_world_removes_level_folders) {
	saveWorld(u"deleted"_s);
	fs::path world = test::worldFolder(u"deleted"_s).toUtf8();
	CHECK(fs::exists(world / "Level3"));
	fs::path outside = fs::path(test::temporaryFolder().toUtf8()) / "outside";
	fs::create_directory(outside);
	std::ofstream(outside / "keep") << "content";
	fs::create_directory_symlink(outside, world / "link");
	WorldSelectDisplay::deleteWorld(u"deleted"_s);
	CHECK(!fs::exists(world));
	CHECK(fs::exists(outside / "keep"));
}

TEST(world_names_cannot_leave_saves) {
	auto isValid = [](const String& name) { return WorldGenDisplay::makeWorldNameInput(u""_s, new ArrayList<String>(), name, true)->isValid(); };
	for (const String& name : {u"."_s, u".."_s, u"a/b"_s, u"a\\b"_s, u"../x"_s}) CHECK(!isValid(name));
	for (const String& name : {u"my world"_s, u"a.b"_s, u"new world (1)"_s, u"mundo é"_s}) CHECK(isValid(name));
}

static void loadArea(Level* level, int tileX, int tileY) {
	test::tickUntil([=] {
		level->loadChunksAround(tileX, tileY);
		return level->isAreaReady(tileX, tileY);
	});
	for (int i = 0; i < 200; i++) { // Also the chunks at the border
		ChunkGenerator::waitUntilIdle();
		level->loadChunksAround(tileX, tileY);
	}
}

/** Opens the world with the loading display, and returns whether it ends with a message. */
static bool loadingShowsMessage(const String& name) {
	Game::setDisplay(nullptr);
	Updater::tick();
	Game::setDisplay(new WorldSelectDisplay());
	Updater::tick();
	WorldSelectDisplay::setWorldName(name, true);
	Game::setDisplay(new LoadingDisplay());
	test::tickUntil([] {
		platform::Timer::pollAll();
		return Game::currentDisplay == nullptr || instanceOf<PopupDisplay>(Game::currentDisplay);
	});
	return Game::currentDisplay != nullptr;
}

TEST(cut_chunk_file_reports_error) {
	test::createWorld(u"cut"_s);
	loadArea(Game::levels[3], 300, 300);
	new Save(u"cut"_s);
	fs::path world = test::worldFolder(u"cut"_s).toUtf8(), chunk = world / "Level3" / "t.4.4.miniplussave";
	CHECK(!loadingShowsMessage(u"cut"_s));
	fs::resize_file(chunk, 1000);
	CHECK(loadingShowsMessage(u"cut"_s));
	CHECK_EQUAL(fs::file_size(chunk), std::uintmax_t(1000));
	fs::remove(chunk);
	CHECK(loadingShowsMessage(u"cut"_s));
	fs::resize_file(world / "Player.miniplussave", 3);
	CHECK(loadingShowsMessage(u"cut"_s));
}

TEST(damaged_index_reports_error) {
	test::createWorld(u"index"_s);
	new Save(u"index"_s);
	SaveWriter::waitUntilIdle();
	fs::path index = fs::path(test::worldFolder(u"index"_s).toUtf8()) / "Level3" / "index.miniplussave";
	CHECK(!loadingShowsMessage(u"index"_s));
	std::ofstream(index) << "0,0,1";
	CHECK(loadingShowsMessage(u"index"_s));
	fs::remove(index);
	CHECK(loadingShowsMessage(u"index"_s));
}

TEST(damaged_world_does_not_hide_the_others) {
	test::createWorld(u"good"_s);
	new Save(u"good"_s);
	SaveWriter::waitUntilIdle();
	fs::path saves = fs::path(test::worldFolder(u"good"_s).toUtf8()).parent_path();
	fs::create_directory(saves / "empty");
	std::ofstream(saves / "empty" / "Game.miniplussave").close();
	fs::create_directory(saves / "missing");
	std::ofstream(saves / "missing" / "Player.miniplussave") << "1";
	WorldSelectDisplay::updateWorlds();
	for (const String& name : {u"good"_s, u"empty"_s, u"missing"_s}) CHECK(WorldSelectDisplay::getWorldNames()->contains(name));
	CHECK(loadingShowsMessage(u"empty"_s));
	WorldSelectDisplay::deleteWorld(u"empty"_s);
	WorldSelectDisplay::deleteWorld(u"missing"_s);
}

/** One end of two stairs is gone. */
TEST(land_with_broken_stairs_is_saved_again) {
	test::createWorld(u"broken"_s);
	Level* upper = Game::levels[3];
	Level* lower = Game::levels[2];
	loadArea(lower, 0, 0);
	loadArea(upper, 0, 0);
	upper->setTile(5, 5, Tiles::get(u"Stairs Down"_s));
	lower->setTile(5, 5, Tiles::get(u"dirt"_s));
	upper->setTile(70, 5, Tiles::get(u"dirt"_s));
	lower->setTile(70, 5, Tiles::get(u"Stairs Up"_s));
	lower->setTile(20, 20, Tiles::get(u"Wood Planks"_s));
	upper->setTile(90, 20, Tiles::get(u"Wood Planks"_s));
	for (int i = 0; i < 2; i++) {
		new Save(u"broken"_s);
		SaveWriter::waitUntilIdle();
		test::loadWorld(u"broken"_s);
		upper = Game::levels[3];
		lower = Game::levels[2];
		CHECK(lower->isGenerated(20, 20));
		CHECK(upper->isGenerated(90, 20));
		CHECK(lower->getTile(20, 20) == Tiles::get(u"Wood Planks"_s));
		CHECK(upper->getTile(90, 20) == Tiles::get(u"Wood Planks"_s));
		CHECK(lower->getTile(5, 5) == Tiles::get(u"Stairs Up"_s));
		CHECK(upper->getTile(70, 5) == Tiles::get(u"Stairs Down"_s));
	}
}

static void putNumber(std::string& bytes, std::size_t position, uint32_t value, int size) {
	for (int i = 0; i < size; i++) bytes[position + i] = static_cast<char>(value >> 8 * i);
}

/** A zip file with one stored entry that is called `a`. */
static std::string createZip(const std::string& content) {
	std::string local(31, '\0'), entry(47, '\0'), end(22, '\0');
	putNumber(local, 0, 0x04034B50, 4);
	putNumber(local, 26, 1, 2);
	local[30] = 'a';
	putNumber(entry, 0, 0x02014B50, 4);
	putNumber(entry, 20, static_cast<uint32_t>(content.size()), 4);
	putNumber(entry, 24, static_cast<uint32_t>(content.size()), 4);
	putNumber(entry, 28, 1, 2);
	entry[46] = 'a';
	putNumber(end, 0, 0x06054B50, 4);
	putNumber(end, 10, 1, 2);
	putNumber(end, 16, static_cast<uint32_t>(local.size() + content.size()), 4);
	return local + content + entry + end;
}

template<class F> static bool failsWithIOException(F action) {
	try {
		action();
	} catch (IOException*) {
		return true;
	}
	return false;
}

TEST(zip_with_huge_entry_is_refused) {
	std::string bytes = createZip("hello");
	auto read = [&] {
		auto* zip = new platform::ZipFile(toFile(writeFile("entry.zip", bytes)));
		return zip->getInputStream(zip->getEntry(u"a"_s))->readString();
	};
	CHECK_EQUAL(read(), u"hello"_s);
	std::size_t entry = 31 + 5;
	putNumber(bytes, entry + 10, 8, 2); // Compressed
	putNumber(bytes, entry + 24, 65 << 20, 4);
	try {
		read();
		CHECK(false);
	} catch (IOException* error) {
		CHECK(error->getMessage().contains(u"too large"_s));
	}
}

/** The first bytes of a PNG image: its signature and its size. */
static std::string createPngHeader(uint32_t width, uint32_t height) {
	std::string bytes("\x89PNG\r\n\x1a\n\0\0\0\rIHDR", 16);
	for (uint32_t value : {width, height})
		for (int shift = 24; shift >= 0; shift -= 8) bytes += static_cast<char>(value >> shift);
	return bytes + std::string("\x08\x06\0\0\0\0\0\0\0", 9);
}

TEST(huge_image_is_refused) {
	try {
		platform::ImageFile::read(platform::ByteStream::open(toFile(writeFile("huge.png", createPngHeader(8193, 16)))->toPath()));
		CHECK(false);
	} catch (IOException* error) {
		CHECK(error->getMessage().contains(u"too large"_s));
	}
}

TEST(deep_json_is_refused) {
	bool refused = false;
	try {
		new JSONArray(String::fromUtf8(std::string(1000000, '[')));
	} catch (JSONException*) {
		refused = true;
	}
	CHECK(refused);
}

TEST(random_bytes_do_not_crash) {
	std::string logo;
	{
		std::ostringstream content;
		content << std::ifstream((platform::Resources::root()->toString() + u"/resources/logo.png"_s).toUtf8(), std::ios::binary).rdbuf();
		logo = content.str();
	}
	const std::string json = "{\"a\": [1, 2.5, true, null, \"x\\u0041\"], \"b\": {\"c\": -7}}";
	Random random(5);
	for (int round = 0; round < 300; round++) {
		std::string zip = createZip("hello"), png = logo, text = json;
		for (std::string* bytes : {&zip, &png, &text})
			for (int i = random.nextInt(6); i >= 0; i--) (*bytes)[random.nextInt(static_cast<int>(bytes->size()))] = static_cast<char>(random.nextInt(256));
		try {
			auto* file = new platform::ZipFile(toFile(writeFile("random.zip", zip)));
			for (platform::ZipEntry* entry : *file->entries()) file->getInputStream(entry);
		} catch (IOException*) {
		}
		try {
			platform::ImageFile::read(platform::ByteStream::open(toFile(writeFile("random.png", png))->toPath()));
		} catch (IOException*) {
		}
		try {
			new JSONObject(String::fromUtf8(text));
		} catch (JSONException*) {
		}
	}
}

TEST(land_is_the_same_after_loading) {
	LevelGen::fixedTileSeed = Long(int64_t(99));
	saveWorld(u"seeds"_s);
	auto* levels = new ArrayList<Level*>();
	for (Level* level : Game::levels) levels->add(level);
	test::loadWorld(u"seeds"_s);
	for (int i = 0; i < levels->size(); i++) CHECK_EQUAL(Game::levels[i]->getSeed(), levels->get(i)->getSeed());
	LevelGen::fixedTileSeed = Long();
}

/** Checks the stairs between the surface and the mines in the chunks near a tile, and returns how many there are. */
static int checkStairs(int tileX, int tileY) {
	int stairs = 0;
	for (int x = tileX - 128; x < tileX + 128; x++) {
		for (int y = tileY - 128; y < tileY + 128; y++) {
			bool down = Game::levels[3]->getTile(x, y)->name.equals(u"STAIRS DOWN"_s);
			CHECK_EQUAL(Game::levels[2]->getTile(x, y)->name.equals(u"STAIRS UP"_s), down);
			stairs += down;
		}
	}
	return stairs;
}

/** Saves and loads the world when only one of the levels was visited, and checks the other one. */
static void visitAfterLoading(const String& name, int visited, int later) {
	int stairs = 0;
	for (int x = -1000; stairs == 0; x -= 1000) { // Not all places have stairs.
		test::createWorld(name);
		loadArea(Game::levels[visited], x, x);
		new Save(name);
		test::loadWorld(name);
		loadArea(Game::levels[later], x, x);
		stairs = checkStairs(x, x);
		int grass = 0;
		for (int tileX = x - 128; tileX < x + 128; tileX++)
			for (int tileY = x - 128; tileY < x + 128; tileY++) grass += Game::levels[2]->getTile(tileX, tileY)->name.equals(u"GRASS"_s);
		CHECK_EQUAL(grass, 0); // Land that was never generated is grass.
	}
}

TEST(mines_exist_below_land_that_was_loaded) { visitAfterLoading(u"below"_s, 3, 2); }
TEST(stairs_lead_back_after_loading) { visitAfterLoading(u"above"_s, 2, 3); }
