#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/MissingItem.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/MissingTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/Mod.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModReload.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/ModsDisplay.h"
#include "platform/Timer.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** Mods that are loaded again while the game runs. */

static fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

static ContentMod* example() {
	for (ContentMod* mod : *ContentMods::getAll())
		if (mod->id.equals(u"example"_s)) return mod;
	return nullptr;
}

static void installExample() {
	fs::remove_all(modsFolder());
	fs::create_directories(modsFolder());
	fs::copy(TEST_EXAMPLE_MOD, modsFolder() / "example", fs::copy_options::recursive);
	ContentMods::reloadAll();
	CHECK(example() != nullptr);
	CHECK_EQUAL(example()->error, u""_s);
}

static void press(const String& action) {
	Game::input->setAction(action, false, true);
	Updater::tick();
}

/** The sizes of all lists that mods add to. */
static std::string sizes() {
	std::ostringstream text;
	text << Tiles::getAll()->size() << ' ' << Items::getAll()->size() << ' ' << Items::getCreativeModeInventory()->invSize();
	for (String station : {u"hands"_s, u"workbench"_s, u"oven"_s, u"furnace"_s, u"anvil"_s, u"enchanter"_s, u"loom"_s, u"dye vat"_s})
		text << ' ' << Recipes::getStation(station)->size();
	for (SpriteLinker::SpriteType* type : SpriteLinker::SpriteType::values()) text << ' ' << Renderer::spriteLinker->getSheetKeys(type)->size();
	return text.str();
}

TEST(content_of_mods_is_forgotten_and_loaded_again) {
	fs::remove_all(modsFolder());
	ContentMods::reloadAll();
	const std::string without = sizes();
	installExample();
	const std::string with = sizes();
	CHECK(with != without);

	ContentMods::setEnabled(example(), false);
	ContentMods::reloadAll();
	CHECK_EQUAL(sizes(), without);
	CHECK(!Tiles::contains(u"example/ruby lamp"_s));
	CHECK(instanceOf<MissingItem>(Items::get(u"example/ruby"_s)));
	CHECK(!EntityRegistry::contains(u"example/ruby imp"_s));
	CHECK_EQUAL(Localization::getLocalized(u"example/ruby lamp"_s, Array<Object*>()), u"example/ruby lamp"_s);

	ContentMods::setEnabled(example(), true);
	for (int i = 0; i < 30; i++) ContentMods::reloadAll();
	CHECK_EQUAL(sizes(), with);
	CHECK(EntityRegistry::contains(u"example/ruby imp"_s));
	CHECK(Items::get(u"example/ruby"_s)->sprite->getSprite() != nullptr);
	Updater::tick();
}

TEST(broken_mod_loads_after_it_is_repaired) {
	installExample();
	const fs::path script = modsFolder() / "example/scripts/ruby king.luau";
	std::ofstream(script) << "this is not a script";
	ContentMods::reloadAll();
	CHECK(example()->error.contains(u"ruby king"_s));
	CHECK(!Items::contains(u"example/ruby"_s));
	fs::copy_file(fs::path(TEST_EXAMPLE_MOD) / "scripts/ruby king.luau", script, fs::copy_options::overwrite_existing);
	ContentMods::reloadAll();
	CHECK_EQUAL(example()->error, u""_s);
	CHECK(Items::contains(u"example/ruby"_s));
}

TEST(turning_a_mod_on_and_off_again_is_no_change) {
	installExample();
	ContentMods::setEnabled(example(), false);
	CHECK(ContentMods::hasChanges());
	ContentMods::setEnabled(example(), true);
	CHECK(!ContentMods::hasChanges());
}

static void waitForWorld() {
	test::tickUntil([] {
		platform::Timer::pollAll(); // Like the loop of the game
		return ModReload::isWorldOpen() && Game::getDisplay() == nullptr && Game::currentDisplay == nullptr;
	});
}

TEST(world_is_opened_again_with_the_new_mods) {
	installExample();
	test::createWorld(u"reload"_s);
	test::tickUntil([] { return Game::getDisplay() == nullptr && Game::player->getLevel()->isAreaReady(Game::player->x >> 4, Game::player->y >> 4); });
	Level* level = Game::levels[Game::currentLevel];
	const int x = Game::player->x, y = Game::player->y, tileX = (x >> 4) + 2, tileY = y >> 4;
	level->setTile(tileX, tileY, Tiles::get(u"example/ruby lamp"_s));
	level->add(EntityRegistry::create(u"example/ruby king"_s, 1), x + 300, y);
	Game::player->getInventory()->add(Items::get(u"example/ruby_7"_s));
	Updater::tick();

	auto leaveModsWith = [](bool enabled) {
		Game::setDisplay(new ModsDisplay());
		Updater::tick();
		ContentMods::setEnabled(example(), enabled);
		press(u"EXIT"_s);
		waitForWorld();
	};
	leaveModsWith(false);
	level = Game::levels[Game::currentLevel];
	CHECK_EQUAL(Game::player->x, x);
	CHECK_EQUAL(Game::player->y, y);
	CHECK_EQUAL(level->getTile(tileX, tileY)->name, u"EXAMPLE/RUBY LAMP"_s);
	CHECK(instanceOf<MissingTile>(level->getTile(tileX, tileY)));
	CHECK(ModCreature::find(level, nullptr) == nullptr);

	leaveModsWith(true);
	level = Game::levels[Game::currentLevel];
	CHECK(level->getTile(tileX, tileY) == Tiles::get(u"example/ruby lamp"_s));
	CHECK(!instanceOf<MissingTile>(level->getTile(tileX, tileY)));
	CHECK(ModCreature::find(level, nullptr) != nullptr);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"example/ruby"_s)), 7);
}

TEST(leaving_the_mods_without_a_change_keeps_the_world) {
	installExample();
	test::createWorld(u"unchanged"_s);
	Level* level = Game::levels[Game::currentLevel];
	Game::setDisplay(new ModsDisplay());
	Updater::tick();
	press(u"EXIT"_s);
	Updater::tick();
	CHECK(Game::levels[Game::currentLevel] == level);
	CHECK(Game::getDisplay() == nullptr);
}

TEST(failed_save_stops_the_reload) {
	installExample();
	test::createWorld(u"unsaved"_s);
	Level* level = Game::levels[Game::currentLevel];
	// A folder where a file has to be written, which also fails for the administrator
	const fs::path file = fs::path(test::worldFolder(u"unsaved"_s).toUtf8()) / "Game.miniplussave";
	fs::remove_all(file);
	fs::create_directories(file / "in the way");
	ContentMods::setEnabled(example(), false);
	CHECK(ModReload::run() == ModReload::Result::SaveFailed);
	CHECK(Game::levels[Game::currentLevel] == level);
	CHECK(Items::contains(u"example/ruby"_s));
	CHECK(ContentMods::hasChanges());
}

namespace {

/** A mod that is compiled into the game. */
class CountingMod : public Mod {
public:
	int starts = 0, stops = 0, ticks = 0;
	String getId() override { return u"counting"_s; }
	String getName() override { return u"Counting"_s; }
	void start() override { starts++; }
	void stop() override { stops++; }
	bool beforeTick() override {
		ticks++;
		return false;
	}
};
CountingMod* counting = nullptr;
const ModRegistration registration([]() -> Mod* { return counting = new CountingMod(); });

} // namespace

TEST(built_in_mod_runs_only_while_it_is_on) {
	fs::remove_all(modsFolder());
	ModLoader::startAll();
	CHECK_EQUAL(counting->starts, 0);
	CHECK(ModLoader::beforeTick());
	CHECK_EQUAL(counting->ticks, 0);

	ModLoader::setEnabled(counting, true);
	CHECK_EQUAL(counting->starts, 1);
	CHECK(!ModLoader::beforeTick());
	ModLoader::setEnabled(counting, false);
	CHECK_EQUAL(counting->stops, 1);
	CHECK(ModLoader::beforeTick());
	CHECK_EQUAL(counting->ticks, 1);
}

TEST(built_in_mod_that_was_on_starts_with_the_game) {
	fs::create_directories(modsFolder());
	std::ofstream(modsFolder() / "built-in.json") << R"(["of another build", "counting"])";
	ModLoader::startAll();
	CHECK_EQUAL(counting->starts, 1);
	ModLoader::setEnabled(counting, false);
	std::ifstream file(modsFolder() / "built-in.json");
	CHECK_EQUAL(std::string(std::istreambuf_iterator<char>(file), {}), std::string(R"(["of another build"])"));
}

TEST(changed_screens_count_while_the_world_goes_on) {
	installExample();
	auto writeScreen = [](const std::string& title) {
		fs::create_directories(modsFolder() / "screens/scripts");
		std::ofstream(modsFolder() / "screens/mod.json") << R"({"api": 4, "id": "screens", "name": "Screens", "version": "1", "interface": "main"})";
		std::ofstream(modsFolder() / "screens/scripts/main.luau") << title;
	};
	writeScreen("function inventory(ui) ui:text('one') end");
	ContentMods::reloadAll();
	test::createWorld(u"Live"_s);
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
	Player* player = Game::player;
	press(u"MENU"_s);
	Updater::tick();
	CHECK(instanceOf<ModScreen>(Game::getDisplay()));
	Display* before = Game::getDisplay();

	writeScreen("function inventory(ui) ui:text('two') end");
	CHECK(ModReload::run(u"screens"_s) == ModReload::Result::Applied);
	CHECK_EQUAL(Game::player, player); // The world was not closed.
	Updater::tick();
	Updater::tick();
	CHECK(instanceOf<ModScreen>(Game::getDisplay())); // The new screen took the place of the old one.
	CHECK(Game::getDisplay() != before);

	writeScreen("function inventory(ui end");
	CHECK(ModReload::run(u"screens"_s) == ModReload::Result::Applied);
	Updater::tick();
	Updater::tick();
	CHECK(!instanceOf<ModScreen>(Game::getDisplay())); // That of the game
	CHECK(Game::getDisplay() != nullptr);
	writeScreen("function inventory(ui) ui:text('three') end");
	CHECK(ModReload::run(u"screens"_s) == ModReload::Result::Applied);
	for (ContentMod* mod : *ContentMods::getAll()) CHECK_EQUAL(mod->error, u""_s);

	CHECK(ModReload::run(u"example"_s) == ModReload::Result::Reopening); // The world is full of its content.
	fs::remove_all(modsFolder());
	waitForWorld();
	ContentMods::reloadAll();
}
