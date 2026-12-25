#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/ExplosionTileTicker.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModEvent.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/mod/WorldNotes.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/ChunkWaitDisplay.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** Rules, events and the scripts of worlds of mods. */

namespace {

fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

void write(const std::string& name, const std::string& content, const std::string& mod = "world") {
	fs::create_directories((modsFolder() / mod / name).parent_path());
	std::ofstream(modsFolder() / mod / name, std::ios::binary) << content;
}

void writeMod(const std::string& more = "", const std::string& id = "world") {
	write("mod.json", R"({"api": 4, "id": ")" + id + R"(", "name": "World", "version": "1")" + (more.empty() ? "" : ", " + more) + "}", id);
}

/** Starts a world with a mod that has the creature "imp". `prepare` adds the files that the test needs. */
void start(const std::function<void()>& prepare) {
	test::createWorld(u"Rules"_s); // Creates the folder
	fs::remove_all(modsFolder());
	writeMod();
	write("creatures.json", R"([{"name": "imp", "health": 5}])");
	fs::create_directories(modsFolder() / "world/textures/creature");
	fs::copy_file(fs::path(TEST_EXAMPLE_MOD) / "textures/creature/ruby imp.png", modsFolder() / "world/textures/creature/imp.png");
	prepare();
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	test::createWorld(u"Rules"_s);
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
	// The player of a random world can start in the sea, where no creature of an event has a place.
	Level* level = Game::levels[Game::currentLevel];
	for (int y = -15; y <= 15; y++) {
		for (int x = -15; x <= 15; x++) level->setTile((Game::player->x >> 4) + x, (Game::player->y >> 4) + y, Tiles::get(u"Grass"_s));
	}
}

void stop() {
	fs::remove_all(modsFolder());
	ContentMods::reloadAll();
}

std::string errorWith(const std::string& file, const std::string& content) {
	write(file, content);
	ContentMods::reloadAll();
	fs::remove(modsFolder() / "world" / file);
	return ContentMods::getAll()->get(0)->error.toUtf8();
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

void tick(int times) {
	for (int i = 0; i < times; i++) {
		Game::player->health = Player::maxHealth;
		Updater::tick();
	}
}

ArrayList<ModCreature*>* imps() {
	auto* found = new ArrayList<ModCreature*>();
	for (Entity* entity : Game::levels[Game::currentLevel]->getEntitiesToSave())
		if (instanceOf<ModCreature>(entity) && !entity->isRemoved()) found->add(cast<ModCreature>(entity));
	return found;
}

void killImps() {
	for (ModCreature* imp : *imps()) imp->health = 0;
	tick(2);
}

} // namespace

TEST(rules_of_mods_change_the_game_and_leave_with_them) {
	start([] {
		write("rules.json", R"({"day length": 200, "hunger": 0, "damage to players": 50, "damage by players": 300, "creature limit": 50, "explosions break tiles": false})");
	});
	Player* player = Game::player;
	Level* level = Game::levels[Game::currentLevel];
	const int time = Updater::tickCount;
	tick(100);
	CHECK_EQUAL(Updater::tickCount - time, 50);
	CHECK_EQUAL(level->maxMobCount, 100 / 2 * (1 + 1)); // Normal difficulty has 200 on the surface.

	player->health = 10;
	player->hurtTime = 0;
	player->hurt(4, Direction::NONE);
	CHECK_EQUAL(player->health, 8);

	auto* pig = new Pig();
	level->add(pig, player->x, player->y);
	const int health = pig->health;
	pig->hurt(player, 2, Direction::NONE);
	CHECK_EQUAL(health - pig->health, 6);
	pig->hurtTime = 0;
	pig->hurt(pig, 1, Direction::NONE); // Not by a player
	CHECK_EQUAL(health - pig->health, 7);

	const int x = player->x >> 4, y = player->y >> 4;
	Tile* before = level->getTile(x, y);
	ExplosionTileTicker::addTicker(level, x, y, 0);
	CHECK_EQUAL(level->getTile(x, y), before);

	fs::remove(modsFolder() / "world/rules.json");
	ContentMods::reloadAll();
	const int later = Updater::tickCount;
	tick(10);
	CHECK_EQUAL(Updater::tickCount - later, 10);
	ExplosionTileTicker::addTicker(level, x, y, 0);
	CHECK(level->getTile(x, y) != before);
	stop();
}

TEST(rule_keeps_items_after_death) {
	start([] { write("rules.json", R"({"keep items": true})"); });
	Player* player = Game::player;
	player->getInventory()->add(Items::get(u"Gem"_s));
	player->activeItem = Items::get(u"Wood Sword"_s);
	player->curArmor = cast<ArmorItem>(Items::get(u"Iron Armor"_s));
	player->armor = 30;
	player->health = 0;
	player->tick();
	CHECK(player->isRemoved());
	for (Entity* entity : Game::levels[Game::currentLevel]->getEntitiesToSave()) CHECK(!instanceOf<DeathChest>(entity));
	World::resetGame();
	CHECK(Game::player != player);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Gem"_s)), 1);
	CHECK(Game::player->activeItem != nullptr);
	CHECK(Game::player->curArmor != nullptr);
	CHECK_EQUAL(Game::player->armor, 30);
	World::resetGame(); // A player that is alive gives nothing to the next one.
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Gem"_s)), 0);
	stop();
}

TEST(rules_of_two_mods_work_together) {
	start([] {
		write("rules.json", R"({"day length": 200, "hunger": 300})");
		writeMod("", "other");
		write("rules.json", R"({"day length": 150, "hunger": 400, "keep items": true})", "other");
	});
	CHECK_EQUAL(ModRules::get().dayLength, 300);
	CHECK_EQUAL(ModRules::get().hunger, 500); // Not more than a single mod could ask for
	CHECK(ModRules::get().keepItems);
	CHECK(ModRules::get().explosionsBreakTiles);
	stop();
}

TEST(wrong_rules_and_events_are_refused) {
	start([] {});
	CHECK(contains(errorWith("rules.json", R"({"gravity": 5})"), "gravity"));
	CHECK(contains(errorWith("rules.json", R"({"day length": 1})"), "day length"));
	CHECK(contains(errorWith("rules.json", R"({"keep items": 1})"), "keep items"));
	CHECK(contains(errorWith("events.json", R"([{"name": "a", "level": "surface", "waves": []}])"), "waves"));
	CHECK(contains(errorWith("events.json", R"([{"name": "a", "level": "surface", "waves": [{"creatures": {"nobody": 1}}]}])"), "nobody"));
	CHECK(contains(errorWith("events.json", R"([{"name": "a", "level": "surface", "waves": [{"creatures": {"imp": 1000}}]}])"), "imp"));
	CHECK(contains(errorWith("events.json", R"([{"name": "a", "level": "moon", "waves": [{"creatures": {"imp": 1}}]}])"), "moon"));
	writeMod(R"("world": "main")");
	CHECK(contains(errorWith("scripts/main.luau", "function opened( end"), "main"));
	stop();
}

static const char* const RAID = R"([{"name": "raid", "title": "The Raid", "level": "surface", "time": "night", "chance": 100, "seconds": 60,
	"waves": [{"creatures": {"imp": 2}}, {"creatures": {"imp": 3}}], "prize": [{"item": "Gem", "min": 4, "max": 4}]}])";

TEST(event_starts_at_night_and_is_won_wave_by_wave) {
	start([] { write("events.json", RAID); });
	Updater::pastDay1 = true;
	tick(5);
	CHECK(ModEvent::getCurrent() == nullptr);
	Updater::changeTimeOfDay(Updater::Time::Night);
	tick(2);
	CHECK(ModEvent::getCurrent() != nullptr);
	CHECK_EQUAL(ModEvent::getCurrent()->getTitle(), u"The Raid (1/2)"_s);
	tick(120);
	CHECK_EQUAL(imps()->size(), 2);
	CHECK_EQUAL(ModEvent::getCurrent()->getPercentLeft(), 100);
	imps()->get(0)->health = 0;
	tick(2);
	CHECK_EQUAL(ModEvent::getCurrent()->getPercentLeft(), 50);
	killImps();
	tick(200);
	CHECK_EQUAL(ModEvent::getCurrent()->getTitle(), u"The Raid (2/2)"_s);
	CHECK_EQUAL(imps()->size(), 3);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Gem"_s)), 0);
	killImps();
	tick(2);
	CHECK(ModEvent::getCurrent() == nullptr);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Gem"_s)), 4);
	tick(200); // Only once in a night
	CHECK(ModEvent::getCurrent() == nullptr);
	stop();
}

TEST(event_is_lost_when_the_time_is_over) {
	start([] { write("events.json", RAID); });
	Updater::pastDay1 = true;
	tick(2);
	Updater::changeTimeOfDay(Updater::Time::Night);
	tick(120);
	CHECK_EQUAL(imps()->size(), 2);
	tick(60 * 60);
	CHECK(ModEvent::getCurrent() == nullptr);
	CHECK_EQUAL(imps()->size(), 0);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Gem"_s)), 0);
	stop();
}

TEST(no_event_in_the_first_night) {
	start([] { write("events.json", RAID); });
	tick(2);
	Updater::pastDay1 = false;
	Updater::changeTimeOfDay(Updater::Time::Night);
	tick(5);
	CHECK(ModEvent::getCurrent() == nullptr);
	stop();
}

TEST(world_script_hears_what_happens) {
	start([] {
		writeMod(R"("world": "main")");
		write("events.json", RAID);
		write("scripts/main.luau", R"(
			local function note(text) world.set("log", (world.get("log") or "") .. text .. ";") end
			function opened() note("opened " .. (world.get("visits") or 0)); world.set("visits", (world.get("visits") or 0) + 1) end
			function timeChanged(time) note(time) end
			function creatureDied(creature) note("dead " .. creature.name) end
			function playerDied(player) note("player") end
			function eventStarted(name) note("start " .. name) end
			function eventEnded(name, won) note("end " .. name .. (won and " won" or " lost")) end
			function tick()
				if world.time() == "night" and not world.event() and not world.get("tried") then
					world.set("tried", true)
					note(tostring(world.startEvent("raid")) .. " " .. tostring(world.startEvent("raid")))
					local event = world.event()
					note(event.name .. " " .. event.title .. " " .. event.wave .. "/" .. event.waves .. " " .. event.left)
					world.stopEvent()
				end
			end)");
	});
	auto log = [] { return WorldNotes::getValue(u"world"_s, u"log"_s); };
	Updater::pastDay1 = false; // The event does not start by itself.
	tick(3);
	auto* pig = new Pig();
	Game::levels[Game::currentLevel]->add(pig, Game::player->x + 100, Game::player->y);
	pig->health = 0;
	tick(3);
	Updater::changeTimeOfDay(Updater::Time::Night);
	tick(3);
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	CHECK_EQUAL(unbox<String>(log()), u"opened 0;dead Pig;night;start world/raid;true false;world/raid The Raid 1/2 2;end world/raid lost;"_s);

	new Save(u"Rules"_s, false);
	CHECK(SaveWriter::waitUntilSaved());
	test::loadWorld(u"Rules"_s);
	tick(3);
	CHECK(unbox<String>(log()).endsWith(u"opened 1;"_s));
	test::createWorld(u"Another"_s);
	tick(3);
	CHECK_EQUAL(unbox<String>(log()), u"opened 0;"_s); // Each world has its own notes.
	stop();
}

TEST(world_script_cannot_fill_the_save) {
	start([] {
		writeMod(R"("world": "main")");
		write("scripts/main.luau", R"(function tick() for i = 1, 100 do world.set("key" .. i, string.rep("x", 100)) end end)");
	});
	tick(2);
	CHECK(contains(ContentMods::getAll()->get(0)->error.toUtf8(), "world.set"));
	stop();
}
