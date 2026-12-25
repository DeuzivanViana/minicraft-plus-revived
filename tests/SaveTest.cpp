#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/PauseDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/core/Action.h"
#include "minicraft/screen/WorldSelectDisplay.h"

#include <SDL3/SDL_events.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>

using namespace minicraft;
namespace fs = std::filesystem;

/** Creates a world in which everything that is saved is always the same. */
static void createFixedWorld(const String& name) {
	test::createWorld(name);
	LevelGen::fixedTileSeed = Long(int64_t(99));
	for (Level* level : Game::levels) {
		level->tick(false); // Moves the added entities to the list of the level.
		level->clearEntities();
		level->chunkManager = new ChunkManager();
		for (int x = -1; x <= 0; x++) {
			for (int y = -1; y <= 0; y++) {
				level->chunkManager->publishChunk(LevelGen::createChunk(x, y, level->depth, 7));
				level->chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_DONE);
			}
		}
	}
	LevelGen::fixedTileSeed = Long();
	World::setWorldSeed(7);
	Updater::tickCount = 1234;
	Updater::gameTime = 5678;
	Player* player = Game::player;
	player->x = 200;
	player->y = -300;
	player->spawnx = 3;
	player->spawny = -4;
	player->shirtColor = 110;
	player->getInventory()->clearInv();
	player->getInventory()->add(Items::get(u"Wood Sword"_s));
	player->getInventory()->add(Items::get(u"Apple"_s), 7);
	auto* chest = new Chest();
	chest->getInventory()->add(Items::get(u"Torch"_s), 3);
	Game::levels[3]->add(player);
	Game::levels[1]->add(chest, 120, -88); // One on each level, because a level saves its entities in any order
	Game::levels[2]->add(new Cow(), 40, 56);
	Game::levels[4]->add(new Sheep(), -72, 24);
	for (Level* level : Game::levels) level->tick(false);
}

static fs::path folderOf(const String& world) { return test::worldFolder(world).toUtf8(); }

static std::string readFile(const fs::path& path) {
	std::ostringstream content;
	content << std::ifstream(path, std::ios::binary).rdbuf();
	return content.str();
}

static std::map<std::string, std::string> readFolder(const fs::path& folder) {
	std::map<std::string, std::string> files;
	for (const auto& entry : fs::recursive_directory_iterator(folder))
		if (entry.is_regular_file()) files[fs::relative(entry.path(), folder).generic_string()] = readFile(entry.path());
	return files;
}

static void saveAndWait(const String& name) {
	new Save(name);
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
}

TEST(saved_files_match_reference) {
	test::Reference reference("save.txt");
	createFixedWorld(u"reference"_s);
	saveAndWait(u"reference"_s);
	auto files = readFolder(folderOf(u"reference"_s));
	reference.check("files", std::to_string(files.size()));
	for (const auto& [name, content] : files) {
		uint64_t hash = 14695981039346656037ULL;
		for (unsigned char byte : content) hash = (hash ^ byte) * 1099511628211ULL;
		reference.check(name, std::to_string(content.size()) + ":" + std::to_string(hash));
	}
}

/** Whether a notification in the language of the game contains the text. */
static bool wasNotified(const String& message) {
	return Game::notifications->contains(Localization::getLocalized(message, Array<Object*>()));
}

TEST(second_save_writes_only_changed_chunks) {
	createFixedWorld(u"changes"_s);
	saveAndWait(u"changes"_s);
	fs::path folder = folderOf(u"changes"_s);
	for (const auto& entry : fs::recursive_directory_iterator(folder))
		if (entry.is_regular_file()) std::ofstream(entry.path(), std::ios::trunc) << "old";
	Game::levels[3]->setTile(-5, 6, Tiles::get(u"Torch"_s)); // In the chunk -1, 0
	saveAndWait(u"changes"_s);
	for (const auto& [name, content] : readFolder(folder)) {
		bool isChunk = name.find("/t.") != std::string::npos || name.find("/d.") != std::string::npos;
		bool isChanged = name.starts_with("Level3/") && name.find(".-1.0.") != std::string::npos;
		CHECK_EQUAL(name + (content == "old" ? " old" : " new"), name + (isChunk && !isChanged ? " old" : " new"));
	}
}

TEST(loaded_world_is_equal_and_unchanged) {
	createFixedWorld(u"loaded"_s);
	for (int depth = World::maxLevelDepth - 1; depth >= World::minLevelDepth; depth--) // Otherwise loading would join the stairs, which this world creates apart.
		for (int x : {-1, 0})
			for (int y : {-1, 0}) Game::levels[World::lvlIdx(depth)]->repairStairs(x * ChunkManager::CHUNK_SIZE, y * ChunkManager::CHUNK_SIZE);
	saveAndWait(u"loaded"_s);
	auto files = readFolder(folderOf(u"loaded"_s));
	test::loadWorld(u"loaded"_s);
	CHECK_EQUAL(Game::player->x, 200);
	for (Level* level : Game::levels) {
		CHECK(!level->chunkManager->getChunk(-1, 0)->changed);
		CHECK(level->chunkManager->getChunkStage(-1, 0) != ChunkManager::CHUNK_STAGE_NONE);
	}
	for (Level* level : Game::levels)
		for (int x = -1; x <= 0; x++)
			for (int y = -1; y <= 0; y++) level->chunkManager->getChunk(x, y)->changed = true;
	Updater::tickCount = 1234;
	saveAndWait(u"loaded"_s);
	auto again = readFolder(folderOf(u"loaded"_s));
	for (const auto& [name, content] : files)
		if (name.starts_with("Level") && name.find("index") == std::string::npos) CHECK(again[name] == content);
}

TEST(failed_save_keeps_old_files_and_notifies) {
	createFixedWorld(u"failure"_s);
	saveAndWait(u"failure"_s);
	Game::notifications->clear();
	fs::path folder = folderOf(u"failure"_s), obstacle = folder / "Level3" / "t.0.0.miniplussave.tmp";
	auto before = readFolder(folder);
	fs::create_directory(obstacle); // The file cannot be written.
	Game::levels[3]->setTile(5, 6, Tiles::get(u"Torch"_s));
	Game::player->x = 999;
	saveAndWait(u"failure"_s);
	CHECK(readFolder(folder) == before);
	CHECK(wasNotified(u"minicraft.notification.save_failed"_s));
	CHECK(!wasNotified(u"minicraft.notification.world_saved"_s));

	fs::remove(obstacle);
	saveAndWait(u"failure"_s);
	CHECK(wasNotified(u"minicraft.notification.world_saved"_s));
	auto after = readFolder(folder);
	CHECK(after["Level3/t.0.0.miniplussave"] != before["Level3/t.0.0.miniplussave"]);
	CHECK_EQUAL(after.size(), before.size());
}

TEST(interrupted_save_keeps_world_loadable) {
	createFixedWorld(u"interrupted"_s);
	saveAndWait(u"interrupted"_s);
	fs::path folder = folderOf(u"interrupted"_s);
	auto before = readFolder(folder);
	for (const char* name : {"Game.miniplussave", "Level0/d.-1.-1.miniplussave", "Level3/index.miniplussave", "Level5/t.0.0.miniplussave",
			 "Inventory.miniplussave", "signs.json"}) {
		// A folder in the place of the file stops the save when the file is replaced.
		createFixedWorld(u"interrupted"_s);
		Game::player->x = 480;
		fs::remove(folder / name);
		fs::create_directories(folder / name / "obstacle");
		saveAndWait(u"interrupted"_s);
		fs::remove_all(folder / name);
		std::ofstream(folder / name, std::ios::binary) << before[name];

		test::loadWorld(u"interrupted"_s);
		CHECK(Game::player->x == 200 || Game::player->x == 480);
		for (Level* level : Game::levels) CHECK(level->chunkManager->getChunkStage(-1, 0) != ChunkManager::CHUNK_STAGE_NONE);
	}
}

TEST(load_waits_for_pending_save) {
	createFixedWorld(u"pending"_s);
	saveAndWait(u"pending"_s);
	for (int x = 201; x < 206; x++) {
		Game::player->x = x;
		for (Level* level : Game::levels) level->chunkManager->getChunk(0, 0)->changed = true;
		new Save(u"pending"_s);
		test::loadWorld(u"pending"_s);
		CHECK_EQUAL(Game::player->x, x);
	}
}

TEST(save_call_is_short) {
	createFixedWorld(u"large"_s);
	ChunkManager* map = Game::levels[3]->chunkManager;
	for (int x = 1; x <= 18; x++)
		for (int y = 1; y <= 18; y++) ChunkGenerator::request(map, x, y, 0, 7);
	ChunkGenerator::waitUntilIdle();
	for (int x = 1; x <= 18; x++)
		for (int y = 1; y <= 18; y++) map->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_DONE);
	int64_t start = System::nanoTime();
	new Save(u"large"_s);
	double milliseconds = static_cast<double>(System::nanoTime() - start) / 1e6;
	SaveWriter::waitUntilIdle();
	std::printf("  call: %.1f ms, with the writing: %.1f ms\n", milliseconds, static_cast<double>(System::nanoTime() - start) / 1e6);
	SaveWriter::poll();
	CHECK(milliseconds < 16);
}

/** What Android tells the game when the player goes to another app, or when somebody calls. */
static void sendToBackground() {
	SDL_Event event {};
	event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
	SDL_PushEvent(&event);
}

static void choose(ListEntry* entry) {
	Game::input->setAction(u"SELECT"_s, true);
	Game::input->tick();
	entry->tick(Game::input);
	Game::input->setAction(u"SELECT"_s, false);
	Game::input->tick();
}

/** Opens the question of the pause menu before leaving, and returns the keys of its entries. */
static std::vector<std::string> askToLeave() {
	Game::setDisplay(new PauseDisplay());
	Updater::tick();
	for (ListEntry* entry : cast<PauseDisplay>(Game::getDisplay())->menus[0]->getEntries()) {
		if (instanceOf<SelectEntry>(entry) && cast<SelectEntry>(entry)->getText().endsWith(u"pause.menu"_s)) choose(entry);
	}
	Updater::tick();
	std::vector<std::string> found;
	for (ListEntry* entry : Game::getDisplay()->menus[0]->getEntries()) {
		if (instanceOf<SelectEntry>(entry)) found.push_back(cast<SelectEntry>(entry)->getText().toUtf8());
	}
	return found;
}

TEST(leaving_after_a_save_does_not_warn) {
	const std::string popup = "minicraft.displays.pause.display.exit_popup.";
	test::createWorld(u"leave"_s);
	Updater::unsavedTicks = 5000;
	CHECK(askToLeave() == (std::vector<std::string> {popup + "cancel", popup + "save", popup + "quit"}));
	Game::setDisplay(nullptr);
	Updater::tick();
	new Save(u"leave"_s);
	SaveWriter::waitUntilIdle();
	for (int i = 0; i < 60; i++) Updater::tick();
	CHECK(askToLeave() == (std::vector<std::string> {popup + "cancel", "minicraft.displays.pause.menu"}));
	Game::player->getInventory()->add(Items::get(u"Gem"_s), 7); // After the save, and saved too
	Array<ListEntry*> entries = Game::getDisplay()->menus[0]->getEntries();
	choose(entries[entries.length - 1]);
	Updater::tick();
	CHECK(instanceOf<TitleDisplay>(Game::getDisplay()));
	std::ifstream file((test::worldFolder(u"leave"_s) + u"/Inventory.miniplussave"_s).toUtf8());
	std::stringstream inventory;
	inventory << file.rdbuf();
	CHECK(inventory.str().find("Gem") != std::string::npos);
}

TEST(background_saves_and_pauses) {
	test::createWorld(u"background"_s);
	Game::player->getInventory()->add(Items::get(u"Gem"_s), 7);
	Game::input->setAction(u"MOVE-LEFT"_s, true);
	sendToBackground(); // Returns after the files are complete, because Android can end the game at any time.
	std::ifstream file((test::worldFolder(u"background"_s) + u"/Inventory.miniplussave"_s).toUtf8());
	std::stringstream inventory;
	inventory << file.rdbuf();
	CHECK(inventory.str().find("Gem") != std::string::npos);
	Updater::tick();
	CHECK(instanceOf<PauseDisplay>(Game::getDisplay()));
	CHECK(!Game::input->inputDown(u"MOVE-LEFT"_s));
	sendToBackground(); // Again with the open menu
	Updater::tick();
	CHECK(instanceOf<PauseDisplay>(Game::getDisplay()));
	Game::setDisplay(nullptr);
}

TEST(background_without_world_saves_nothing) {
	Renderer::readyToRenderGameplay = false;
	WorldSelectDisplay::setWorldName(u"unfinished"_s, false);
	sendToBackground();
	CHECK(!(new File(test::worldFolder(u"unfinished"_s)))->exists());
}

TEST(background_after_leaving_world_finishes_the_save) {
	createFixedWorld(u"left"_s);
	std::atomic<bool> isWritten = false;
	auto* batch = new SaveBatch(u"left"_s, false);
	batch->add(test::worldFolder(u"left"_s) + u"/Game.miniplussave"_s, lambda<Supplier<String>>([&]() -> String {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		isWritten = true;
		return u"2.3.0"_s;
	}));
	SaveWriter::submit(batch);
	Renderer::readyToRenderGameplay = false; // The title is open.
	sendToBackground();
	bool wasWritten = isWritten;
	SaveWriter::waitUntilIdle();
	CHECK(wasWritten);
}

TEST(background_saves_while_sleeping) {
	test::createWorld(u"asleep"_s);
	Updater::tickCount = Updater::sleepStartTime;
	Game::player->getInventory()->add(Items::get(u"Gem"_s), 7);
	(new Bed())->use(Game::player);
	CHECK(Bed::inBed(Game::player));
	sendToBackground();
	CHECK(readFile(folderOf(u"asleep"_s) / "Inventory.miniplussave").find("Gem") != std::string::npos);
	Bed::removePlayers();
	Game::setDisplay(nullptr);
}

TEST(failed_save_is_shown_outside_of_the_world) {
	createFixedWorld(u"full"_s);
	saveAndWait(u"full"_s);
	fs::create_directory(folderOf(u"full"_s) / "Player.miniplussave.tmp"); // The file cannot be written.
	new Save(u"full"_s);
	Renderer::readyToRenderGameplay = false;
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
	Updater::tick();
	CHECK(instanceOf<PopupDisplay>(Game::getDisplay()));
	Game::setDisplay(nullptr);
}
