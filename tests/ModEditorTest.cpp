#include "TestFramework.h"

#include "dev/game/ModEditor.h"

#include "minicraft/core/Game.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "platform/Image.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
using dev::ModEditor;
namespace fs = std::filesystem;

/** What the developer mode writes into the folders of mods. */

namespace {

fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

void start() {
	fs::remove_all(modsFolder());
	ModEditor::createMod(u"mine"_s, u"My \"first\" mod"_s);
}

void checkLoads() {
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->size(), 1);
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
}

template<class F> std::string errorOf(F action) {
	try {
		action();
	} catch (Exception* e) {
		return e->getMessage().toUtf8();
	}
	return "";
}

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

} // namespace

TEST(editor_creates_a_mod_that_loads) {
	start();
	checkLoads();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->name, u"My \"first\" mod"_s);
	CHECK_EQUAL(ModEditor::getMods()->size(), 1);
	CHECK_EQUAL(ModEditor::getMods()->get(0), u"mine"_s);
	CHECK(contains(errorOf([] { ModEditor::createMod(u"mine"_s, u"Again"_s); }), "exists"));
	CHECK(errorOf([] { ModEditor::createMod(u"../bad"_s, u"Bad"_s); }) != "");
	CHECK(errorOf([] { ModEditor::createMod(u"empty"_s, u""_s); }) != "");
	CHECK_EQUAL(ModEditor::getMods()->size(), 1);
}

TEST(editor_adds_items_tiles_and_creatures_that_load) {
	start();
	ModEditor::ItemForm item;
	item.name = u"blue gem"_s;
	ModEditor::add(u"mine"_s, item);
	item.name = u"blue sword"_s;
	item.title = u"Sword of \\ Blue"_s;
	item.type = u"tool"_s;
	item.tool = u"sword"_s;
	item.attack = 7;
	ModEditor::add(u"mine"_s, item);
	for (String type : {u"food"_s, u"armor"_s}) {
		item.name = u"blue "_s + type;
		item.type = type;
		ModEditor::add(u"mine"_s, item);
	}
	ModEditor::TileForm tile;
	tile.name = u"blue block"_s;
	tile.light = 5;
	tile.withItem = true;
	ModEditor::add(u"mine"_s, tile);
	ModEditor::CreatureForm creature;
	creature.name = u"blue beast"_s;
	creature.size = 32;
	creature.health = 50;
	creature.drop = u"blue gem"_s;
	creature.caves = true;
	creature.chance = 20;
	creature.withScript = true;
	ModEditor::add(u"mine"_s, creature);
	creature.name = u"blue boss"_s;
	creature.boss = true;
	creature.withScript = false;
	ModEditor::add(u"mine"_s, creature);
	checkLoads();

	CHECK(Items::contains(u"mine/blue gem"_s));
	CHECK_EQUAL(cast<ToolItem>(Items::get(u"mine/blue sword"_s))->getExtraAttack(), 7);
	CHECK(Tiles::contains(u"mine/blue block"_s));
	CHECK(instanceOf<TileItem>(Items::get(u"mine/blue block"_s)));
	ModCreature::Kind* kind = ContentMods::getAll()->get(0)->findCreature(u"blue beast"_s);
	CHECK_EQUAL(kind->health, 50);
	CHECK_EQUAL(kind->size, 32);
	CHECK(kind->controlled);
	CHECK_EQUAL(kind->spawn.chance, 20);
	CHECK(ContentMods::getAll()->get(0)->findCreature(u"blue boss"_s)->boss);
	// The corners of round pictures let the ground through.
	auto* picture = new File(String::fromUtf8((modsFolder() / "mine/textures/item/blue gem.png").string()));
	Array<int> pixels = platform::ImageFile::read(platform::ByteStream::open(picture->toPath(), 100000))->getPixels();
	CHECK_EQUAL(static_cast<unsigned>(pixels[0]) >> 24, 0u);
	CHECK_EQUAL(static_cast<unsigned>(pixels[8 * 4 + 4]) >> 24, 255u);
	fs::remove_all(modsFolder());
}

TEST(editor_keeps_what_the_author_wrote) {
	start();
	const std::string before = "[\n  {\"type\":\"material\",   \"name\": \"old thing\"}   \n]\n";
	ModEditor::write(u"mine"_s, u"items.json"_s, String::fromUtf8(before));
	ModEditor::ItemForm item;
	item.name = u"new thing"_s;
	ModEditor::add(u"mine"_s, item);
	const std::string after = ModEditor::read(u"mine"_s, u"items.json"_s).toUtf8();
	CHECK(contains(after, "{\"type\":\"material\",   \"name\": \"old thing\"}"));
	CHECK(contains(after, "new thing"));
	CHECK(contains(errorOf([&] { ModEditor::add(u"mine"_s, item); }), "twice"));
	item.name = u"Bad/name"_s;
	CHECK(errorOf([&] { ModEditor::add(u"mine"_s, item); }) != "");
	CHECK_EQUAL(ModEditor::read(u"mine"_s, u"items.json"_s).toUtf8(), after);

	// A picture that is there stays.
	const fs::path picture = modsFolder() / "mine/textures/item/painted.png";
	fs::copy_file(fs::path(TEST_EXAMPLE_MOD) / "textures/item/ruby.png", picture);
	const auto size = fs::file_size(picture);
	item.name = u"painted"_s;
	ModEditor::add(u"mine"_s, item);
	CHECK_EQUAL(fs::file_size(picture), size);
	fs::remove_all(modsFolder());
}

TEST(editor_only_writes_text_files_of_mods) {
	start();
	ModEditor::write(u"mine"_s, u"scripts/main.luau"_s, u"-- Ação\n"_s);
	CHECK_EQUAL(ModEditor::read(u"mine"_s, u"scripts/main.luau"_s), u"-- Ação\n"_s);
	ModEditor::write(u"mine"_s, u"lang/pt-br.json"_s, u"{}"_s);
	ArrayList<String>* files = ModEditor::getFiles(u"mine"_s);
	CHECK_EQUAL(files->size(), 3);
	CHECK_EQUAL(files->get(0), u"mod.json"_s);
	for (String path : {u"../disabled.json"_s, u"scripts/../../x.luau"_s, u"/tmp/x.json"_s, u"icon.png"_s, u"scripts/a.lua"_s, u"C:x.json"_s, u""_s}) {
		CHECK(errorOf([&] { ModEditor::write(u"mine"_s, path, u"{}"_s); }) != "");
		CHECK(errorOf([&] { ModEditor::read(u"mine"_s, path); }) != "");
	}
	CHECK(errorOf([] { ModEditor::write(u".."_s, u"x.json"_s, u"{}"_s); }) != "");
	CHECK(errorOf([] { ModEditor::write(u"nobody"_s, u"x.json"_s, u"{}"_s); }) != "");
	CHECK(contains(errorOf([] { ModEditor::write(u"mine"_s, u"mod.json"_s, u"{\"api\": 4,"_s); }), "mod.json")); // Not JSON
	checkLoads(); // The file from before is still there.
	fs::remove_all(modsFolder());
}
