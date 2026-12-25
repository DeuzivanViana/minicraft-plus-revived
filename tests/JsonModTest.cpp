#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/FoodItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/MissingItem.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/Mod.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/ModsDisplay.h"
#include "minicraft/screen/RecipeMenu.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "platform/Platform.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** Mods that players put into the folder `mods`. */

static fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

static void write(const fs::path& path, const std::string& content) {
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << content;
}

static std::string read(const fs::path& path) {
	std::ifstream file(path, std::ios::binary);
	return std::string(std::istreambuf_iterator<char>(file), {});
}

static std::string modJson(const std::string& id) {
	return R"({"api": 1, "id": ")" + id + R"(", "name": "Test", "version": "1"})";
}

/** Writes a mod whose textures are all there. */
static void writeMod(const std::string& id, const std::string& items, const std::string& tiles = "", const std::string& recipes = "") {
	write(modsFolder() / id / "mod.json", modJson(id));
	if (!items.empty()) write(modsFolder() / id / "items.json", items);
	if (!tiles.empty()) write(modsFolder() / id / "tiles.json", tiles);
	if (!recipes.empty()) write(modsFolder() / id / "recipes.json", recipes);
	write(modsFolder() / id / "textures/item/thing.png", read(fs::path(TEST_EXAMPLE_MOD) / "textures/item/ruby.png"));
	write(modsFolder() / id / "textures/tile/block.png", read(fs::path(TEST_EXAMPLE_MOD) / "textures/tile/ruby lamp.png"));
}

static ContentMod* find(const String& id) {
	for (ContentMod* mod : *ContentMods::getAll())
		if (mod->id.equals(id)) return mod;
	return nullptr;
}

/** Every test starts without mods. Content stays registered until the game ends, so each test has mods with ids of its own. */
static void removeMods() { fs::remove_all(modsFolder()); }

static void installExample() {
	static bool installed = false;
	if (installed) return;
	installed = true;
	removeMods();
	fs::create_directories(modsFolder());
	fs::copy(TEST_EXAMPLE_MOD, modsFolder() / "example", fs::copy_options::recursive);
	ContentMods::loadAll();
	CHECK(find(u"example"_s) != nullptr);
	CHECK_EQUAL(find(u"example"_s)->error, u""_s);
}

/** A zip archive without compression. */
static std::string zip(const std::vector<std::pair<std::string, std::string>>& files) {
	std::string data, index;
	auto number = [](std::string& target, unsigned value, int bytes) {
		for (int i = 0; i < bytes; i++) target += static_cast<char>(value >> (8 * i));
	};
	for (const auto& [name, content] : files) {
		auto offset = static_cast<unsigned>(data.size());
		auto size = static_cast<unsigned>(content.size()), length = static_cast<unsigned>(name.size());
		number(data, 0x04034B50, 4), number(data, 0, 14), number(data, size, 4), number(data, size, 4), number(data, length, 2), number(data, 0, 2);
		data += name + content;
		number(index, 0x02014B50, 4), number(index, 0, 16), number(index, size, 4), number(index, size, 4), number(index, length, 2);
		number(index, 0, 12), number(index, offset, 4);
		index += name;
	}
	auto start = static_cast<unsigned>(data.size()), size = static_cast<unsigned>(index.size());
	data += index;
	number(data, 0x06054B50, 4), number(data, 0, 6), number(data, static_cast<unsigned>(files.size()), 2);
	number(data, size, 4), number(data, start, 4), number(data, 0, 2);
	return data;
}

static Array<uint8_t> bytesOf(const std::string& text) {
	Array<uint8_t> bytes(static_cast<int>(text.size()));
	for (int i = 0; i < bytes.length; i++) bytes[i] = static_cast<uint8_t>(text[static_cast<std::size_t>(i)]);
	return bytes;
}

TEST(example_mod_adds_its_items) {
	installExample();
	CHECK(instanceOf<FoodItem>(Items::get(u"example/ruby pie"_s)));
	CHECK(instanceOf<ArmorItem>(Items::get(u"example/ruby armor"_s)));
	CHECK(instanceOf<TileItem>(Items::get(u"example/ruby lamp"_s)));
	CHECK_EQUAL(Items::get(u"example/ruby"_s)->getDisplayName(), u" 1 Ruby"_s);
	CHECK_EQUAL(Items::get(u"example/ruby lamp"_s)->getDisplayName(), u" 1 Lamp of Rubies"_s);
	Item* sword = Items::get(u"example/ruby sword"_s);
	CHECK_EQUAL(cast<ToolItem>(sword)->dur, 400);
	CHECK_EQUAL(cast<ToolItem>(sword->copy())->getData(), u"example/ruby sword_400"_s);
	CHECK(!sword->equals(Items::get(u"Gem Sword"_s)));
	CHECK(!Items::get(u"Gem Sword"_s)->equals(sword));
	CHECK(cast<ToolItem>(sword)->getAttackDamageBonus(new Pig()) >= 27); // 15 of a gem sword and 12 more
	CHECK(sword->sprite->getSprite() != nullptr);
}

TEST(example_mod_tile_is_placed_broken_and_saved) {
	installExample();
	test::createWorld(u"lamps"_s);
	Level* level = Game::levels[3];
	level->loadChunksAround(0, 0);
	test::tickUntil([&] { return level->isGenerated(5, 5); });
	level->setTile(5, 5, Tiles::get(u"grass"_s));
	Item* lamp = Items::get(u"example/ruby lamp"_s);
	CHECK(lamp->interactOn(level->getTile(5, 5), level, 5, 5, Game::player, Direction::DOWN));
	Tile* tile = level->getTile(5, 5);
	CHECK_EQUAL(tile->name, u"EXAMPLE/RUBY LAMP"_s);
	CHECK_EQUAL(tile->getLightRadius(level, 5, 5), 8);
	CHECK(!tile->mayPass(level, 5, 5, Game::player));
	new Save(u"lamps"_s);
	SaveWriter::waitUntilIdle();
	SaveWriter::poll();
	test::loadWorld(u"lamps"_s);
	level = Game::levels[3];
	CHECK_EQUAL(level->getTile(5, 5)->name, u"EXAMPLE/RUBY LAMP"_s);
	tile->hurt(level, 5, 5, Game::player, 50, Direction::DOWN); // Without the tool
	CHECK_EQUAL(level->getTile(5, 5)->name, u"EXAMPLE/RUBY LAMP"_s);
	Item* pickaxe = Items::get(u"Gem Pickaxe"_s);
	for (int i = 0; i < 2 && level->getTile(5, 5) == tile; i++) {
		Game::player->stamina = Player::maxStamina;
		CHECK(tile->interact(level, 5, 5, Game::player, pickaxe, Direction::DOWN));
	}
	CHECK_EQUAL(level->getTile(5, 5)->name, u"DIRT"_s);
}

TEST(example_mod_recipes_can_be_crafted) {
	installExample();
	test::createWorld(u"crafts"_s);
	Recipe* found = nullptr;
	for (Recipe* recipe : *Recipes::workbenchRecipes)
		if (recipe->getProduct()->getName().equals(u"example/ruby lamp"_s)) found = recipe;
	CHECK(found != nullptr);
	CHECK_EQUAL(found->getAmount(), 2);
	Inventory* inventory = Game::player->getInventory();
	inventory->add(Items::get(u"example/ruby_1"_s));
	inventory->add(Items::get(u"Torch_2"_s));
	CHECK(found->craft(Game::player));
	CHECK_EQUAL(inventory->count(Items::get(u"example/ruby lamp"_s)), 2);
	CHECK_EQUAL(inventory->count(Items::get(u"example/ruby"_s)), 0);
	auto* display = new CraftingDisplay(Recipes::workbenchRecipes, u"Workbench"_s, Game::player); // Nothing is unlocked in a new world
	CHECK_EQUAL(cast<RecipeMenu>(display->menus[0])->getNumOptions(), 1);
}

TEST(textures_of_mods_survive_reloading_resource_packs) {
	installExample();
	auto lamp = [] { return Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Tile, u"example/ruby lamp"_s); };
	CHECK(lamp() != nullptr);
	ResourcePackDisplay::reloadResources();
	CHECK(lamp() != nullptr);
}

TEST(damaged_mods_are_refused_as_a_whole) {
	removeMods();
	const std::string good = R"([{"name": "thing", "type": "material"}])";
	const std::vector<std::pair<std::string, std::vector<std::string>>> mods {
		{"syntax", {"[{", "", ""}},
		{"notalist", {R"({"name": "thing"})", "", ""}},
		{"notype", {R"([{"name": "thing"}])", "", ""}},
		{"badtype", {R"([{"name": "thing", "type": "bomb"}])", "", ""}},
		{"typo", {R"([{"name": "thing", "type": "food", "feed": 3, "feeed": 3}])", "", ""}},
		{"wrongkind", {R"([{"name": "thing", "type": "food", "feed": "3"}])", "", ""}},
		{"toomuch", {R"([{"name": "thing", "type": "food", "feed": 2000000000}])", "", ""}},
		{"badname", {R"([{"name": "../../thing", "type": "material"}])", "", ""}},
		{"separator", {R"([{"name": "thing_1", "type": "material"}])", "", ""}},
		{"notexture", {R"([{"name": "other", "type": "material"}])", "", ""}},
		{"twice", {R"([{"name": "thing", "type": "material"}, {"name": "Thing", "type": "material"}])", "", ""}},
		{"badtile", {R"([{"name": "thing", "type": "tile", "tile": "nothing"}])", "", ""}},
		{"baddrop", {good, R"([{"name": "block", "drops": [{"item": "nothing"}]}])", ""}},
		{"badlight", {good, R"([{"name": "block", "light": 5000}])", ""}},
		{"badcost", {good, "", R"([{"station": "anvil", "makes": "thing", "needs": {"nothing": 1}}])"}},
		{"badstation", {good, "", R"([{"station": "moon", "makes": "thing", "needs": {"Wood": 1}}])"}},
		{"free", {good, "", R"([{"station": "anvil", "makes": "thing", "needs": {}}])"}},
	};
	for (const auto& [id, files] : mods) writeMod(id, files[0], files[1], files[2]);
	writeMod("good", good, R"([{"name": "block"}])");
	writeMod("small", good);
	write(modsFolder() / "small/textures/item/thing.png", read(fs::path(TEST_EXAMPLE_MOD) / "textures/tile/ruby lamp.png"));
	write(modsFolder() / "newer/mod.json", R"({"api": 99, "id": "newer", "name": "Newer", "version": "1"})");
	write(modsFolder() / "escape/mod.json", R"({"api": 1, "id": "../x", "name": "Escape", "version": "1"})");
	write(modsFolder() / "noise.zip", "this is not an archive");
	write(modsFolder() / "large/mod.json", std::string(2 << 20, ' '));
	int items = Items::getAll()->size(), recipes = Recipes::anvilRecipes->size();
	ContentMods::loadAll();
	for (const auto& mod : mods) {
		ContentMod* loaded = find(String::fromUtf8(mod.first));
		if (loaded == nullptr || loaded->error.isEmpty()) test::fail(__FILE__, __LINE__, mod.first + " was not refused");
	}
	int failed = 0;
	for (ContentMod* mod : *ContentMods::getAll()) failed += !mod->error.isEmpty();
	CHECK_EQUAL(failed, static_cast<int>(mods.size()) + 5);
	CHECK_EQUAL(find(u"good"_s)->error, u""_s);
	CHECK(find(u"typo"_s)->error.contains(u"feeed"_s));
	CHECK_EQUAL(Items::getAll()->size(), items + 1);
	CHECK_EQUAL(Recipes::anvilRecipes->size(), recipes);
	CHECK(!Tiles::contains(u"baddrop/block"_s));
}

TEST(second_mod_with_the_same_id_is_refused) {
	removeMods();
	writeMod("same", R"([{"name": "thing", "type": "material"}])");
	fs::copy(modsFolder() / "same", modsFolder() / "same2", fs::copy_options::recursive);
	ContentMods::loadAll();
	CHECK_EQUAL(ContentMods::getAll()->size(), 2);
	CHECK(ContentMods::getAll()->get(0)->error.isEmpty());
	CHECK(!ContentMods::getAll()->get(1)->error.isEmpty());
}

TEST(mods_are_read_from_archives) {
	removeMods();
	std::string texture = read(fs::path(TEST_EXAMPLE_MOD) / "textures/item/ruby.png");
	const std::string items = R"([{"name": "thing", "type": "material"}])";
	write(modsFolder() / "flat.zip", zip({{"mod.json", modJson("flat")}, {"items.json", items}, {"textures/item/thing.png", texture}}));
	write(modsFolder() / "inner.zip", zip({{"inner/mod.json", modJson("inner")}, {"inner/items.json", items}, {"inner/textures/item/thing.png", texture}}));
	ContentMods::loadAll();
	CHECK(!instanceOf<MissingItem>(Items::get(u"flat/thing"_s)));
	CHECK(!instanceOf<MissingItem>(Items::get(u"inner/thing"_s)));
}

TEST(archives_are_imported) {
	removeMods();
	std::string archive = zip({{"mod.json", modJson("sent")}, {"../../../escaped.txt", "x"}});
	CHECK_EQUAL(ContentMods::importArchive(bytesOf(archive))->id, u"sent"_s);
	CHECK(fs::exists(modsFolder() / "sent.zip"));
	CHECK(!fs::exists(modsFolder() / "../../../escaped.txt"));
	for (const std::string& bad : {std::string("nothing"), zip({{"mod.json", modJson("../bad")}}), zip({{"other.json", "{}"}})}) {
		bool refused = false;
		try {
			ContentMods::importArchive(bytesOf(bad));
		} catch (IOException*) {
			refused = true;
		}
		CHECK(refused);
	}
	CHECK_EQUAL(static_cast<int>(std::distance(fs::directory_iterator(modsFolder()), {})), 1);
	ContentMods::loadAll();
	CHECK_EQUAL(ContentMods::getAll()->size(), 1);
}

TEST(mods_are_turned_off) {
	removeMods();
	writeMod("off", R"([{"name": "thing", "type": "material"}])");
	ContentMods::loadAll();
	CHECK(!ContentMods::hasChanges());
	ContentMods::setEnabled(find(u"off"_s), false);
	CHECK(ContentMods::hasChanges());
	CHECK_EQUAL(read(modsFolder() / "disabled.json"), std::string("[\"off\"]"));
}

TEST(disabled_mods_are_not_loaded) {
	removeMods();
	writeMod("other", R"([{"name": "thing", "type": "material"}])");
	write(modsFolder() / "disabled.json", R"(["other"])");
	ContentMods::loadAll();
	CHECK(!find(u"other"_s)->enabled);
	CHECK(instanceOf<MissingItem>(Items::get(u"other/thing"_s)));
}

TEST(damaged_list_of_disabled_mods_is_ignored) {
	removeMods();
	writeMod("still", R"([{"name": "thing", "type": "material"}])");
	write(modsFolder() / "disabled.json", "[{]");
	ContentMods::loadAll();
	CHECK(find(u"still"_s)->enabled);
	CHECK(!instanceOf<MissingItem>(Items::get(u"still/thing"_s)));
}

TEST(mods_screen_shows_every_mod) {
	removeMods();
	writeMod("shown", R"([{"name": "thing", "type": "material"}])");
	writeMod("broken", "[");
	writeMod("picture", "[]");
	fs::copy(fs::path(TEST_INTERFACE_MOD) / "icon.png", modsFolder() / "picture/icon.png");
	ContentMods::loadAll();
	CHECK(find(u"picture"_s)->getIcon() != nullptr);
	CHECK(find(u"shown"_s)->getIcon() == nullptr);
	auto* display = new ModsDisplay();
	CHECK_EQUAL(display->menus[0]->getNumOptions(), 2 + 3 + ModLoader::getAll()->size()); // And the buttons to import and reload
	platform::Window::show();
	Game::setDisplay(display);
	Renderer::render();
}
