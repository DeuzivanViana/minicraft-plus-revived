#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModProjectile.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "platform/Image.h"
#include "platform/Platform.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** Creatures, projectiles and items of mods, and the API of their scripts. */

namespace {

fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

void write(const fs::path& path, const std::string& content) {
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << content;
}

void writePicture(const fs::path& path, int width, int height) {
	fs::create_directories(path.parent_path());
	auto* image = new platform::Image(width, height);
	image->fillRect(0, 0, width, height, static_cast<int>(0xFFC02040));
	platform::ImageFile::writePng(image, new File(String::fromUtf8(path.string())));
}

const char* const BEAST = R"({"name": "beast", "health": 100, "speed": 2, "script": "beast"})";

struct TestMod {
	std::string creatures = std::string("[") + BEAST + "]", items, projectiles = R"([{"name": "shot", "damage": 3}])", script;
	int api = 2;

	ContentMod* install(const std::string& id) const {
		fs::remove_all(modsFolder());
		fs::path folder = modsFolder() / id;
		write(folder / "mod.json", R"({"api": )" + std::to_string(api) + R"(, "id": ")" + id + R"(", "name": "Test", "version": "1"})");
		if (!creatures.empty()) write(folder / "creatures.json", creatures);
		if (!projectiles.empty()) write(folder / "projectiles.json", projectiles);
		if (!items.empty()) write(folder / "items.json", items);
		write(folder / "scripts/beast.luau", script);
		writePicture(folder / "textures/creature/beast.png", 64, 16);
		writePicture(folder / "textures/creature/giant.png", 192, 48);
		writePicture(folder / "textures/projectile/shot.png", 8, 8);
		writePicture(folder / "textures/item/thing.png", 8, 8);
		ContentMods::loadAll();
		return ContentMods::getAll()->get(0);
	}
};

/** Uses the mod of the repository, which has to work as it is. */
ContentMod* installExample() {
	fs::remove_all(modsFolder());
	fs::create_directories(modsFolder());
	fs::copy(TEST_EXAMPLE_MOD, modsFolder() / "example", fs::copy_options::recursive);
	ContentMods::loadAll();
	return ContentMods::getAll()->get(0);
}

/** Creates a world with a flat place, in which the player stands. */
Level* openWorld(const String& name) {
	test::createWorld(name);
	Level* level = Game::levels[3];
	Game::player->x = Game::player->y = 8;
	level->loadChunksAround(0, 0);
	test::tickUntil([&] { return level->isGenerated(-12, -12) && level->isGenerated(12, 12); });
	for (int x = -12; x <= 12; x++)
		for (int y = -12; y <= 12; y++) level->setTile(x, y, Tiles::get(u"dirt"_s));
	for (Entity* entity : level->getEntityArray())
		if (!instanceOf<Player>(entity)) entity->remove();
	Game::player->x = Game::player->y = 8;
	Settings::set(u"diff"_s, box(u"minicraft.settings.difficulty.normal"_s));
	int time = Updater::gameTime;
	test::tickUntil([&] { return Game::getDisplay() == nullptr && Updater::gameTime > time + 1; }); // The game waits for land first.
	return level;
}

ModCreature* create(const String& name, Level* level, int x, int y) {
	auto* creature = cast<ModCreature>(EntityRegistry::create(name, 1));
	level->add(creature, x, y);
	return creature;
}

/** What the button for attacking does. */
void attack(Player* player) {
	struct Access : Player {
		using Player::attack;
	};
	(player->*&Access::attack)();
}

void tickTimes(int count) {
	test::tickUntil([&] { return count-- == 0; });
}

template<class T> int count(Level* level) {
	int found = 0;
	for (Entity* entity : level->getEntitiesToSave()) found += instanceOf<T>(entity) && !entity->isRemoved();
	return found;
}

std::string textOf(ModCreature* creature, const char16_t* key) {
	Object* value = creature->getData(String(key, static_cast<int>(std::u16string_view(key).size())));
	return value == nullptr ? "nil" : value->toString().toUtf8();
}

void checkContains(const String& text, const std::string& part) {
	if (text.toUtf8().find(part) == std::string::npos) test::fail(__FILE__, __LINE__, "\"" + text.toUtf8() + "\" does not have \"" + part + "\"");
}

} // namespace

TEST(creature_follows_its_script) {
	TestMod mod;
	mod.script = "function spawned(self) self.data.born = true end\n"
				 "function tick(self) local p = self:nearestPlayer() if p then self:moveTowards(p) end\n"
				 "if self:every(10) then self.data.tens = (self.data.tens or 0) + 1 end end\n"
				 "function touched(self, player) self.data.touched = player.name end\n"
				 "function hurt(self, damage, by) self.data.last = `{damage} {by and by.name}` end\n";
	ContentMod* loaded = mod.install("follow");
	CHECK_EQUAL(loaded->error, u""_s);
	Level* level = openWorld(u"follow"_s);
	ModCreature* beast = create(u"follow/beast"_s, level, 100, 8);
	tickTimes(25);
	CHECK_EQUAL(textOf(beast, u"born"), std::string("true"));
	CHECK_EQUAL(textOf(beast, u"tens"), std::string("2.0"));
	CHECK(beast->x < 90);
	tickTimes(80);
	CHECK_EQUAL(textOf(beast, u"touched"), std::string("Player"));
	beast->hurt(Game::player, 7, Direction::NONE);
	CHECK_EQUAL(textOf(beast, u"last"), std::string("7 Player"));
	CHECK_EQUAL(beast->health, 93);
	CHECK_EQUAL(loaded->error, u""_s);
}

TEST(creature_and_player_have_the_documented_api) {
	TestMod mod;
	mod.script = R"(
function tick(self)
	if self.data.done then return end
	self.data.done = true
	local player = self:nearestPlayer()
	assert(self.name == "api/beast" and self.level == 0 and not self.isPlayer and player.isPlayer)
	assert(self.x == 40 and self.y == 8 and self.health == 100 and self.maxHealth == 100)
	assert(self:distanceTo(player) == 32)
	assert(self == self and self ~= player)
	self:hurt(30) assert(self.health == 70)
	self:heal(10) assert(self.health == 80)
	self:heal(1000) assert(self.health == 100)
	assert(player.maxHealth == 10 and player.direction == "down" and player.directionX == 0 and player.directionY == 1)
	assert(player:payStamina(2))
	player:give("Wood", 7) player:give("Gem Sword") player:notify("Hello")
	assert(not self:teleport(9e6, 9e6)) assert(self:teleport(60, 20) and self.x == 60)
	self:moveAway(player) self:stop()
	assert(self:shoot("shot", 1, 0) and self:shootAround("shot", 8) and player:shoot("shot", 0, 2))
	local other = world.spawn("beast", self.level, 100, 100)
	assert(other and other ~= self and world.isAlive("beast", 0) and not world.isAlive("beast", 1))
	other.data.done = true
	local near = world.creatures(0, 100, 100, 20) assert(#near == 1 and near[1] == other)
	other:remove() assert(not other:isValid())
	assert(({morning = 1, day = 1, evening = 1, night = 1})[world.time()])
	world.playSound("bossdeath") world.notifyAll("Everybody") world.drop("Stone", 0, 20, 20, 3)
	self.data.text = "a:b,[c]_ç" self.data.yes = false self.data.gone = 1 self.data.gone = nil
	print("a", 1, nil, self, {})
	self.data.passed = true
end)";
	ContentMod* loaded = mod.install("api");
	Level* level = openWorld(u"api"_s);
	int wood = Game::player->getInventory()->count(Items::get(u"Wood"_s));
	ModCreature* beast = create(u"api/beast"_s, level, 40, 8);
	tickTimes(2);
	CHECK_EQUAL(loaded->error, u""_s);
	CHECK_EQUAL(textOf(beast, u"passed"), std::string("true"));
	CHECK_EQUAL(textOf(beast, u"text"), std::string("a:b,[c]_ç"));
	CHECK_EQUAL(textOf(beast, u"gone"), std::string("nil"));
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Wood"_s)), wood + 7);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Gem Sword"_s)), 1);
	CHECK(Game::notifications->contains(u"Hello"_s) && Game::notifications->contains(u"Everybody"_s));
	CHECK_EQUAL(count<ModProjectile>(level), 10);
	CHECK_EQUAL(count<ItemEntity>(level), 3);
}

TEST(wrong_use_of_the_api_stops_only_that_mod) {
	int number = 0;
	for (const auto& [code, message] : std::vector<std::pair<std::string, std::string>> {
			 {"self.sise = 3", "sise"}, {"return self.sise", "sise"}, {"self:jump()", "jump"}, {"world.spawn('nothing', 0, 0, 0)", "nothing"},
			 {"world.spawn('beast', 7, 0, 0)", "argument 2"}, {"world.spawn('beast', 0, 0/0, 0)", "argument 3"},
			 {"self:shoot('shot', 1e9, 0)", "argument 2"}, {"self:nearestPlayer():moveTowards(self)", "creatures of this mod"},
			 {"self:payStamina(1)", "players"}, {"self.data.x = {}", "data"}, {"self.data.x = 0/0", "data"},
			 {"self.data.x = string.rep('a', 2000)", "data"}, {"for i = 1, 40 do self.data['k' .. i] = 1 end", "data"},
			 {"self:hurt(-1)", "argument 1"}, {"self.hurt(5)", "colon"}, {"world.notifyAll('a\\nb')", "line"},
			 {"world.drop('nothing', 0, 0, 0)", "nothing"}, {"self:remove() self:hurt(1)", "isValid"}, {"while true do end", "too long"},
			 {"local t = {} while true do t[#t + 1] = string.rep('a', 1e5) .. #t end", "memory"},
			 {"pcall(world.spawn, 'beast', 0, 1e9, 0) error('own')", "own"}}) {
		std::string id = "wrong" + std::to_string(++number);
		TestMod mod;
		mod.script = "\nfunction tick(self) " + code + " end";
		ContentMod* loaded = mod.install(id);
		CHECK_EQUAL(loaded->error, u""_s);
		Level* level = openWorld(String::fromUtf8(id));
		ModCreature* beast = create(String::fromUtf8(id) + u"/beast"_s, level, 40, 8);
		tickTimes(3);
		if (loaded->error.isEmpty()) test::fail(__FILE__, __LINE__, "no error: " + code);
		checkContains(loaded->error, message);
		checkContains(loaded->error, number == 20 ? "" : "scripts/beast.luau:2:");
		CHECK(Game::notifications->size() > 0);
		if (number != 18) {
			CHECK(!beast->isRemoved());
			beast->hurt(Game::player, 1000, Direction::NONE); // It can still be killed.
			tickTimes(3);
			CHECK(beast->isRemoved());
		}
	}
}

TEST(damaged_creatures_and_scripts_are_refused) {
	std::vector<std::pair<TestMod, std::string>> mods;
	auto creature = [&](const std::string& text, const std::string& message) {
		TestMod mod;
		mod.creatures = "[" + text + "]";
		mods.emplace_back(mod, message);
	};
	creature(R"({"name": "beast"})", "health");
	creature(R"({"name": "beast", "health": 0})", "health");
	creature(R"({"name": "beast", "health": 1, "size": 24})", "size");
	creature(R"({"name": "beast", "health": 1, "size": 32})", "beast.png");
	creature(R"({"name": "beast", "health": 1, "script": "other"})", "other.luau");
	creature(R"({"name": "beast", "health": 1, "script": "../mod"})", "../mod");
	creature(R"({"name": "beast", "health": 1, "drops": [{"item": "nothing"}]})", "nothing");
	creature(R"({"name": "beast", "health": 1, "boss": true, "spawn": {"levels": ["sky"], "chance": 5}})", "boss");
	creature(R"({"name": "beast", "health": 1, "spawn": {"levels": ["moon"], "chance": 5}})", "moon");
	creature(R"({"name": "beast", "health": 1, "spawn": {"levels": [], "chance": 5}})", "levels");
	creature(R"({"name": "beast", "health": 1, "spawn": {"levels": ["sky"], "chance": 5, "time": "noon"}})", "time");
	creature(R"({"name": "beast", "health": 1, "helth": 1})", "helth");
	for (const auto& [script, message] : std::vector<std::pair<std::string, std::string>> {
			 {"function tick(", "scripts/beast.luau:1"}, {"error('bad')", "bad"}, {"while true do end", "too long"},
			 {"world.spawn('beast', 0, 0, 0)", "scripts/beast.luau:1"}, {"require('../../secret')", "secret"}}) {
		TestMod mod;
		mod.script = script;
		mods.emplace_back(mod, message);
	}
	TestMod old;
	old.api = 1;
	mods.emplace_back(old, "api");
	old.creatures = old.projectiles = "";
	old.items = R"([{"name": "thing", "type": "material", "script": "beast"}])";
	mods.emplace_back(old, "api");
	TestMod shot;
	shot.projectiles = R"([{"name": "shot", "lifetime": 100000}])";
	mods.emplace_back(shot, "lifetime");
	int number = 0;
	for (const auto& [mod, message] : mods) {
		std::string id = "refused" + std::to_string(++number);
		ContentMod* loaded = mod.install(id);
		if (loaded->error.isEmpty()) test::fail(__FILE__, __LINE__, "not refused: " + message);
		checkContains(loaded->error, message);
		CHECK(!EntityRegistry::contains(String::fromUtf8(id) + u"/beast"_s));
	}
}

TEST(creatures_of_mods_are_saved) {
	TestMod mod;
	mod.script = "function tick(self) end function spawned(self) self.data.count = (self.data.count or 0) + 1 self.data.text = 'x:y,[z]_' end";
	CHECK_EQUAL(mod.install("saved")->error, u""_s);
	Level* level = openWorld(u"saved"_s);
	create(u"saved/beast"_s, level, 40, 8)->health = 42;
	tickTimes(3);
	new Save(u"saved"_s);
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
	test::loadWorld(u"saved"_s);
	ModCreature* beast = nullptr;
	for (Entity* entity : Game::levels[3]->getEntitiesToSave())
		if (instanceOf<ModCreature>(entity)) beast = cast<ModCreature>(entity);
	CHECK(beast != nullptr);
	CHECK_EQUAL(beast->health, 42);
	CHECK_EQUAL(textOf(beast, u"text"), std::string("x:y,[z]_"));
	tickTimes(3);
	CHECK_EQUAL(textOf(beast, u"count"), std::string("2.0"));
	CHECK_EQUAL(beast->x, 40);
}

TEST(damaged_saves_of_creatures_are_repaired) {
	CHECK_EQUAL(TestMod().install("repair")->error, u""_s);
	Level* level = openWorld(u"repair"_s);
	for (const char* rest : {"9999999:-", "-5:-", "x:-", "50:zz", "50:7b", "50:7b2261223a5b315d7d", "50:7b2261223a317", "50", "50:"}) {
		int before = count<ModCreature>(level);
		Load::loadEntity(u"repair/beast[40:8:"_s + String::fromUtf8(rest) + u":3]"_s, Game::VERSION, true);
		CHECK_EQUAL(count<ModCreature>(level), before + 1);
	}
	for (Entity* entity : level->getEntitiesToSave())
		if (instanceOf<ModCreature>(entity)) CHECK(cast<ModCreature>(entity)->health >= 1 && cast<ModCreature>(entity)->health <= 100);
	tickTimes(3);
}

TEST(scripts_cannot_fill_the_world) {
	TestMod mod;
	mod.script = "function tick(self) for i = 1, 300 do world.spawn('beast', 0, i % 100, 60) end self:shootAround('shot', 64, 0)\n"
				 "world.drop('Stone', 0, 0, 0, 100) for i = 1, 1000 do world.notifyAll('x') end end";
	ContentMod* loaded = mod.install("many");
	Level* level = openWorld(u"many"_s);
	create(u"many/beast"_s, level, 100, 8);
	tickTimes(1);
	CHECK(Game::notifications->size() <= 200);
	Updater::tick();
	CHECK(count<ModCreature>(level) <= 201);
	CHECK(count<ModProjectile>(level) <= 500);
	CHECK(count<ItemEntity>(level) <= 400);
	if (!loaded->error.isEmpty()) checkContains(loaded->error, "too long");
}

TEST(only_one_boss_of_a_kind_lives_in_a_level) {
	TestMod mod;
	mod.creatures = R"([{"name": "giant", "title": "The Giant", "health": 500, "size": 48, "boss": true, "touch damage": 2, "score": 1000,
		"drops": [{"item": "Gem", "min": 4, "max": 4}], "script": "beast"}])";
	mod.script = "function tick(self) if self.data.asked == nil then self.data.asked = world.spawn('giant', 0, 0, 100) == nil end end\n"
				 "function died(self) world.notifyAll('It is over') end";
	CHECK_EQUAL(mod.install("boss")->error, u""_s);
	Level* level = openWorld(u"boss"_s);
	CHECK(ModCreature::find(level, nullptr) == nullptr);
	ModCreature* giant = create(u"boss/giant"_s, level, 60, 8);
	tickTimes(3);
	CHECK_EQUAL(textOf(giant, u"asked"), std::string("true"));
	CHECK_EQUAL(count<ModCreature>(level), 1);
	CHECK(ModCreature::find(level, nullptr) == giant);
	Renderer::render(); // With the bar
	Game::player->x = Game::player->y = -150; // Out of the way of the gems
	int score = Game::player->getScore();
	giant->hurt(Game::player, 500, Direction::NONE);
	tickTimes(3);
	CHECK(giant->isRemoved());
	CHECK_EQUAL(count<ItemEntity>(level), 4);
	CHECK(Game::player->getScore() >= score);
	CHECK(Game::notifications->contains(u"It is over"_s));
	create(u"boss/giant"_s, level, 60, 8);
	tickTimes(2);
	openWorld(u"boss2"_s); // Another world, in the middle of the fight
	CHECK(ModCreature::find(Game::levels[3], nullptr) == nullptr);
}

TEST(large_creatures_do_not_enter_walls) {
	TestMod mod;
	mod.creatures = R"([{"name": "giant", "health": 500, "size": 48, "speed": 4, "script": "beast"}])";
	mod.script = "function tick(self) local p = self:nearestPlayer() if p then self:moveTowards(p) end end";
	CHECK_EQUAL(mod.install("walls")->error, u""_s);
	Level* level = openWorld(u"walls"_s);
	for (int y = -12; y <= 12; y++) level->setTile(4, y, Tiles::get(u"rock"_s));
	ModCreature* giant = create(u"walls/giant"_s, level, 120, 8);
	tickTimes(100);
	CHECK(giant->x < 110);
	CHECK(giant->x - 12 >= 5 * 16 - 1);
}

TEST(projectiles_hit_the_other_side) {
	TestMod mod;
	mod.projectiles = R"([{"name": "shot", "damage": 3, "lifetime": 60}])";
	mod.script = "function tick(self) if self:every(5) and not self.data.shot then self.data.shot = true self:shoot('shot', -6, 0) end end";
	CHECK_EQUAL(mod.install("shots")->error, u""_s);
	Level* level = openWorld(u"shots"_s);
	ModCreature* first = create(u"shots/beast"_s, level, 100, 8);
	ModCreature* second = create(u"shots/beast"_s, level, 60, 8);
	int health = Game::player->health;
	tickTimes(40);
	CHECK(Game::player->health < health);
	CHECK_EQUAL(second->health, 100); // Shots of creatures do not hit other creatures.
	CHECK_EQUAL(count<ModProjectile>(level), 0);
	for (int y = -12; y <= 12; y++) level->setTile(2, y, Tiles::get(u"rock"_s));
	health = Game::player->health = 10;
	first->setData(u"shot"_s, nullptr);
	second->setData(u"shot"_s, nullptr);
	tickTimes(40);
	CHECK(Game::player->health >= 9);
}

TEST(creatures_of_mods_appear_by_themselves) {
	TestMod mod;
	mod.creatures = R"([{"name": "beast", "health": 5, "spawn": {"levels": ["surface"], "time": "any", "chance": 100}},
		{"name": "giant", "health": 5, "size": 48, "spawn": {"levels": ["caves"], "chance": 100}}])";
	CHECK_EQUAL(mod.install("nature")->error, u""_s);
	Level* level = openWorld(u"nature"_s);
	test::tickUntil([&] { return count<ModCreature>(level) > 0; });
	for (Entity* entity : level->getEntitiesToSave())
		if (instanceOf<ModCreature>(entity)) CHECK_EQUAL(cast<ModCreature>(entity)->getKind()->name, u"nature/beast"_s);
}

TEST(items_with_scripts_do_something) {
	TestMod mod;
	mod.items = R"([{"name": "thing", "type": "material", "script": "beast"}])";
	mod.script = "function use(player, item) player:notify(item) return player.health < 10 end";
	CHECK_EQUAL(mod.install("used")->error, u""_s);
	openWorld(u"used"_s);
	Player* player = Game::player;
	player->activeItem = Items::get(u"used/thing_3"_s)->copy();
	attack(player);
	CHECK(Game::notifications->contains(u"used/thing"_s));
	CHECK_EQUAL(cast<StackableItem>(player->activeItem)->count, 3);
	player->health = 5;
	attack(player);
	CHECK_EQUAL(cast<StackableItem>(player->activeItem)->count, 2);
	attack(player);
	attack(player);
	CHECK(player->activeItem == nullptr);
	CHECK_EQUAL(Items::get(u"used/thing_3"_s)->getData(), u"used/thing_3"_s);
}

TEST(tools_with_scripts_do_something) {
	TestMod mod;
	mod.items = R"([{"name": "thing", "type": "tool", "tool": "sword", "level": 4, "durability": 50, "script": "beast"}])";
	mod.script = "function use(player) player:shoot('shot', player.directionX * 4, player.directionY * 4) return true end\n"
				 "function hit(player, target, damage) if target.name == 'tools/beast' then target.data.hit = damage end end";
	CHECK_EQUAL(mod.install("tools")->error, u""_s);
	Level* level = openWorld(u"tools"_s);
	Player* player = Game::player;
	player->activeItem = Items::get(u"tools/thing"_s)->copy();
	CHECK_EQUAL(player->activeItem->getData(), u"tools/thing_50"_s);
	ModCreature* beast = create(u"tools/beast"_s, level, 8, 20);
	tickTimes(1);
	player->dir = Direction::DOWN;
	attack(player);
	CHECK(beast->health < 100);
	CHECK_EQUAL(textOf(beast, u"hit"), (u""_s + static_cast<double>(100 - beast->health)).toUtf8());
	CHECK_EQUAL(count<ModProjectile>(level), 1);
	CHECK(cast<ToolItem>(player->activeItem)->dur < 50);
}

TEST(ruby_king_is_fought_from_beginning_to_end) {
	ContentMod* mod = installExample();
	CHECK_EQUAL(mod->error, u""_s);
	Level* level = openWorld(u"king"_s);
	Player* player = Game::player;
	player->activeItem = Items::get(u"example/ruby crown_2"_s)->copy();
	Updater::changeTimeOfDay(Updater::Time::Day);
	attack(player);
	CHECK_EQUAL(cast<StackableItem>(player->activeItem)->count, 2); // Not by day
	Updater::changeTimeOfDay(Updater::Time::Night);
	attack(player);
	CHECK_EQUAL(cast<StackableItem>(player->activeItem)->count, 1);
	attack(player);
	CHECK_EQUAL(cast<StackableItem>(player->activeItem)->count, 1); // It is already here.
	ModCreature* king = ModCreature::find(level, nullptr);
	CHECK(king != nullptr);
	auto fight = [&](int ticks, int kingHealth) {
		int shots = 0, damage = 0;
		for (int i = 0; i < ticks; i++) {
			tickTimes(1);
			damage += Player::baseHealth - player->health;
			player->health = Player::baseHealth;
			king->health = kingHealth;
			shots = Math::max(shots, count<ModProjectile>(level));
		}
		CHECK(damage > 0);
		return shots;
	};
	CHECK(fight(260, 3000) <= 6);
	CHECK_EQUAL(textOf(king, u"phase"), std::string("1.0"));
	king->hurt(player, 1600, Direction::NONE);
	CHECK_EQUAL(textOf(king, u"phase"), std::string("2.0"));
	CHECK(fight(310, 1400) >= 9);
	if (const char* picture = std::getenv("TEST_PICTURE")) {
		Renderer::render();
		platform::ImageFile::writePng(Renderer::getImage(), new File(String::fromUtf8(picture)));
	}
	new Save(u"king"_s); // In the middle of the fight
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
	test::loadWorld(u"king"_s);
	level = Game::levels[3];
	player = Game::player;
	king = ModCreature::find(level, nullptr);
	CHECK(king != nullptr);
	CHECK_EQUAL(king->health, 1400);
	CHECK_EQUAL(textOf(king, u"phase"), std::string("2.0"));
	king->hurt(player, 1400, Direction::NONE);
	tickTimes(3);
	CHECK(king->isRemoved());
	int rubies = player->getInventory()->count(Items::get(u"example/ruby"_s));
	for (Entity* entity : level->getEntitiesToSave())
		if (instanceOf<ItemEntity>(entity)) rubies += cast<ItemEntity>(entity)->item->getName().equals(u"example/ruby"_s);
	CHECK(rubies >= 15);
	CHECK_EQUAL(mod->error, u""_s);
}

TEST(ruby_sword_throws_splinters) {
	CHECK_EQUAL(installExample()->error, u""_s);
	Level* level = openWorld(u"sword"_s);
	auto* pig = new Pig();
	level->add(pig, 8, 60);
	tickTimes(2);
	Game::player->dir = Direction::DOWN;
	Game::player->activeItem = Items::get(u"example/ruby sword"_s)->copy();
	attack(Game::player);
	CHECK_EQUAL(count<ModProjectile>(level), 1);
	int health = pig->health;
	for (int i = 0; i < 20 && pig->health == health; i++) {
		pig->x = 8; // Or it may walk out of the way.
		pig->y = 60;
		tickTimes(1);
	}
	CHECK(pig->health < health);
}
