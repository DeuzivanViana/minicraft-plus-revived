#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModReload.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PauseDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "platform/Image.h"

#include <filesystem>
#include <fstream>
#include <vector>

using namespace minicraft;
namespace fs = std::filesystem;

/** Screens of mods: the parts, what the player does to them, and the actions on items. */

namespace {

fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

void write(const fs::path& path, const std::string& content) {
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << content;
}

void install(const std::string& id, const std::string& script, int api = 3, const std::string& more = "") {
	const fs::path folder = modsFolder() / id;
	write(folder / "mod.json", R"({"api": )" + std::to_string(api) + R"(, "id": ")" + id + R"(", "name": "Test", "version": "1", "interface": "main")" + more + "}");
	write(folder / "scripts/main.luau", script);
}

ContentMod* load(const std::string& script) {
	fs::remove_all(modsFolder());
	install("test", script);
	ContentMods::reloadAll();
	ContentMod* mod = ContentMods::getAll()->get(0);
	CHECK_EQUAL(mod->error, u""_s);
	return mod;
}

/** A world with an empty inventory, and a mod with this script. */
ContentMod* start(const std::string& script) {
	test::createWorld(u"Interface"_s);
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));
	Game::player->getInventory()->clearInv();
	Game::player->activeItem = nullptr;
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
	return load(script);
}

void open(Display* display) {
	Game::setDisplay(display);
	Updater::tick();
	Updater::tick();
}

ModScreen* screen() { return cast<ModScreen>(Game::getDisplay()); }

/** Presses keys, each in a tick of its own. */
void press(std::initializer_list<const char*> keys) {
	for (const char* key : keys) {
		String name = String::fromUtf8(key);
		Game::input->setAction(name, true);
		Updater::tick();
		Game::input->setAction(name, false);
		Updater::tick();
	}
}

void type(const String& text) {
	for (char16_t c : text.toCharArray()) Game::input->keyTyped(c);
	Updater::tick();
}

void tap(int x, int y) {
	Game::getDisplay()->tap(x, y);
	Updater::tick();
}

/** What the script put into the text field "out", to look at its variables. */
std::string out() { return screen()->getMemory()->texts->getOrDefault(u"out"_s, u""_s).toUtf8(); }

void give(const char* name, int count = 1) {
	Item* item = Items::get(String::fromUtf8(name))->copy();
	if (instanceOf<StackableItem>(item)) cast<StackableItem>(item)->count = count;
	Game::player->getInventory()->add(item);
}

int count(Inventory* inventory, const char* name) { return inventory->count(Items::get(String::fromUtf8(name))); }
Inventory* inventory() { return Game::player->getInventory(); }

/** All pixels of the picture, to compare it. */
std::vector<int> picture() {
	Renderer::render();
	Array<int> pixels = Renderer::getImage()->getPixels();
	return std::vector<int>(pixels.begin(), pixels.end());
}

} // namespace

TEST(keys_of_mods_open_their_screens) {
	start("");
	fs::remove_all(modsFolder());
	const char* keys = R"(, "keys": [{"name": "map", "key": "M", "title": "Open the map"}])";
	install("test", "function key(ui, player, name) ui:open('screen', name) end function screen(ui, player, text) ui:setText('out', text) end", 3, keys);
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	CHECK_EQUAL(Game::input->getMapping(u"TEST/MAP"_s), u"M"_s);
	Game::input->setAction(u"TEST/MAP"_s, true);
	Updater::tick();
	Game::input->setAction(u"TEST/MAP"_s, false);
	Updater::tick();
	CHECK_EQUAL(out(), std::string("map"));
	Game::setDisplay(nullptr);

	Game::input->setKey(u"TEST/MAP"_s, u"N"_s); // The choice of the player stays while the mod is off.
	ContentMod* mod = ContentMods::getAll()->get(0);
	ContentMods::setEnabled(mod, false);
	ContentMods::reloadAll();
	CHECK_EQUAL(Game::input->getMapping(u"TEST/MAP"_s), u"NO_KEY"_s);
	bool saved = false;
	for (String key : Game::input->getSavedKeys()) saved |= key.equals(u"TEST/MAP;N"_s);
	CHECK(saved);
	ContentMods::setEnabled(ContentMods::getAll()->get(0), true);
	ContentMods::reloadAll();
	CHECK_EQUAL(Game::input->getMapping(u"TEST/MAP"_s), u"N"_s);
	Game::input->resetKeyBindings();
	CHECK_EQUAL(Game::input->getMapping(u"TEST/MAP"_s), u"M"_s);
}

TEST(mods_change_the_status_display) {
	start("");
	Updater::tick();
	const std::vector<int> before = picture();
	load("function hud(ui, player) end");
	Updater::tick();
	const std::vector<int> same = picture();
	load("function hud(ui, player) for _, part in {'hearts', 'stamina', 'hunger', 'held'} do ui:hide(part) end end");
	Updater::tick();
	const std::vector<int> hidden = picture();
	load("function hud(ui, player) ui:move('hearts', 0, -100) ui:at(0, 0, ui.width, 20) ui:text('Hello') end");
	Updater::tick();
	picture();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	const int width = Renderer::getImage()->getWidth(), row = (Renderer::HEIGHT - 12) * width; // Through the hearts
	auto isSame = [&](const std::vector<int>& other) { return std::equal(before.begin() + row, before.begin() + row + 60, other.begin() + row); };
	CHECK(isSame(same));
	CHECK(!isSame(hidden));
	load("function hud(ui) error('x') end");
	Updater::tick();
	CHECK(isSame(picture()));
}

TEST(mods_arrange_the_menus) {
	start("");
	fs::remove_all(modsFolder());
	install("test", "");
	write(modsFolder() / "test/menus.json", R"({"pause": [{"title": "World", "entries": ["pause.save", "no such entry", "achievements"]}]})");
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	auto* pause = new PauseDisplay();
	Array<ListEntry*> entries = pause->menus[0]->getEntries();
	CHECK_EQUAL(entries[0]->toString(), u"World"_s);
	CHECK_EQUAL(cast<SelectEntry>(entries[1])->getText(), u"minicraft.displays.pause.save"_s);
	CHECK_EQUAL(cast<SelectEntry>(entries[2])->getText(), u"minicraft.displays.achievements"_s);
	CHECK_EQUAL(cast<SelectEntry>(entries[4])->getText(), u"minicraft.displays.pause.return"_s); // Not named
	open(pause);
	Renderer::render();
	press({"cursor-down", "cursor-down"});
	Game::setDisplay(nullptr);
	for (const char* broken : {"[]", R"({"other": []})", R"({"pause": [{"entries": [1]}]})", R"({"pause": 5})"}) {
		write(modsFolder() / "test/menus.json", broken);
		ContentMods::reloadAll();
		CHECK(ContentMods::getAll()->get(0)->error.startsWith(u"menus.json"_s));
	}
}

TEST(interfaces_change_without_opening_the_world_again) {
	start("function inventory(ui) ui:text('x') end");
	Level* level = Game::levels[Game::currentLevel];
	open(new PlayerInvDisplay(Game::player));
	CHECK(instanceOf<ModScreen>(Game::getDisplay()));
	ContentMods::setEnabled(ContentMods::getAll()->get(0), false);
	CHECK(ModReload::run() == ModReload::Result::Applied);
	CHECK(!ContentMods::hasChanges());
	Updater::tick();
	Updater::tick();
	CHECK(instanceOf<PlayerInvDisplay>(Game::getDisplay())); // The screen of the game takes over.
	Game::setDisplay(nullptr);
	ContentMods::setEnabled(ContentMods::getAll()->get(0), true);
	CHECK(ModReload::run() == ModReload::Result::Applied);
	open(new PlayerInvDisplay(Game::player));
	CHECK(instanceOf<ModScreen>(Game::getDisplay()));
	CHECK(Game::levels[Game::currentLevel] == level);
	Game::setDisplay(nullptr);
}

TEST(mod_screens_replace_those_of_the_game) {
	start("function inventory(ui, player) ui:window('Bag', 8, 4, 272, 160) ui:text(player.name) end");
	open(new PlayerInvDisplay(Game::player));
	CHECK(instanceOf<ModScreen>(Game::getDisplay()));
	Renderer::render();
	press({"exit"});
	CHECK(Game::getDisplay() == nullptr);
	open(new CraftingDisplay(Recipes::craftRecipes, u"Crafting"_s, Game::player, true)); // The mod has no function for it.
	CHECK(instanceOf<CraftingDisplay>(Game::getDisplay()));
	Game::setDisplay(nullptr);
}

TEST(mod_screens_can_be_shown_before_their_first_tick) {
	start("function inventory(ui) ui:text('x') end"); // The picture for a guest can be sent before the script described the screen.
	auto* opened = cast<ModScreen>(ModInterface::replace(new PlayerInvDisplay(Game::player)));
	CHECK_EQUAL(opened->getTouchActions().length, 0);
	Renderer::render();
}

TEST(mod_screens_have_grids_and_lists) {
	start(R"(
function inventory(ui)
	ui:window("Test", 8, 4, 272, 160)
	local cells = {}
	for i = 1, 20 do cells[i] = {icon = "Wood", count = i} end
	local cell = ui:grid("grid", cells, 9)
	local row = ui:list("list", {"one", "two", "three"})
	local used = if ui:activated("grid") then "grid" elseif ui:activated("list") then "list" else ""
	if used ~= "" then last = used end
	ui:setText("out", `{cell} {row} {last}`)
end)");
	open(new PlayerInvDisplay(Game::player));
	CHECK_EQUAL(out(), std::string("1 1 nil"));
	press({"cursor-right", "cursor-right", "cursor-down"});
	CHECK_EQUAL(out(), std::string("12 1 nil"));
	press({"cursor-down"}); // The last row has only two cells.
	CHECK_EQUAL(out(), std::string("20 1 nil"));
	press({"select"});
	CHECK_EQUAL(out(), std::string("20 1 grid"));
	press({"cursor-down"}); // To the list, whose selection stays
	CHECK_EQUAL(screen()->getMemory()->focus, u"list"_s);
	press({"cursor-down", "select"});
	CHECK_EQUAL(out(), std::string("20 2 list"));

	const int x = 16 + 18 * 4 + 5, y = 24 + 5; // The fifth cell
	tap(x, y);
	CHECK_EQUAL(out(), std::string("5 2 list"));
	tap(x, y);
	CHECK_EQUAL(out(), std::string("5 2 grid"));
	Renderer::render();
	Game::setDisplay(nullptr);
}

TEST(mod_screens_have_tabs_buttons_and_toggles) {
	start(R"(
presses = 0
function inventory(ui)
	ui:window("", 8, 4, 272, 160)
	local tab = ui:tabs("tabs", {{icon = "Wood", text = "Items"}, {icon = "Torch", text = "Craft"}})
	ui:columns(1, 1)
	if ui:button("a" .. tab, "Left") then presses += 1 end
	ui:nextColumn()
	local on = ui:toggle("switch", "Right")
	ui:endColumns()
	ui:setText("out", `{tab} {presses} {on}`)
end)");
	open(new PlayerInvDisplay(Game::player));
	press({"select"});
	CHECK_EQUAL(out(), std::string("1 1 false"));
	press({"cursor-right", "select"});
	CHECK_EQUAL(out(), std::string("1 1 true"));
	press({"page-down"});
	CHECK_EQUAL(out(), std::string("2 1 true"));
	CHECK_EQUAL(screen()->getMemory()->focus, u"a2"_s);
	press({"cursor-up", "cursor-left"}); // The tabs can have the focus too.
	CHECK_EQUAL(out(), std::string("1 1 true"));
	Game::setDisplay(nullptr);
}

TEST(mod_screens_have_text_fields) {
	start(R"(
keys = 0
function inventory(ui)
	ui:window("Test", 8, 4, 272, 160)
	local text = ui:field("text", {hint = "Search", max = 8})
	if ui:key("drop-one", "Drop") or ui:pressed("menu") then keys += 1 end
	if ui:activated("text") then sent = text ui:setText("text", "") end
	ui:list("list", {"one", "two"})
	ui:setText("out", `{text}|{keys}|{sent}`)
end)");
	open(new PlayerInvDisplay(Game::player));
	CHECK(Game::getDisplay()->isTyping());
	Game::input->setAction(u"drop-one"_s, true); // The letter Q is only written.
	Game::input->setAction(u"menu"_s, true);
	type(u"Qué\bção"_s);
	Game::input->releaseAll();
	CHECK_EQUAL(out(), std::string("Qução|0|nil"));
	type(u"123456"_s);
	CHECK_EQUAL(out(), std::string("Qução123|0|nil"));
	press({"select"});
	CHECK_EQUAL(out(), std::string("|0|Qução123"));
	press({"cursor-down", "drop-one"});
	CHECK(!Game::getDisplay()->isTyping());
	CHECK_EQUAL(out(), std::string("|1|Qução123"));
	type(u"abc"_s); // The field does not have the focus.
	CHECK_EQUAL(out(), std::string("|1|Qução123"));
	press({"cursor-up", "exit"});
	CHECK(Game::getDisplay() == nullptr);
}

TEST(broken_mod_screens_give_way_to_those_of_the_game) {
	for (const char* script : {"error('broken')", "while true do end", "for i = 1, 5000 do ui:at(0, 0, 100, 100) ui:text('x') end", "ui:text({})",
			 "ui:grid('a', {}, 9) ui:grid('a', {}, 9)", "ui:nextColumn()", "ui:columns(0 / 0)", "kept = kept or ui kept:text('x')"}) {
		ContentMod* mod = start(std::string("function inventory(ui) ") + script + " end");
		open(new PlayerInvDisplay(Game::player));
		Updater::tick();
		CHECK(instanceOf<PlayerInvDisplay>(Game::getDisplay()));
		CHECK(!mod->error.isEmpty());
		press({"exit"});
		CHECK(Game::getDisplay() == nullptr);
	}
}

TEST(strange_sizes_in_mod_screens_are_harmless) {
	start(R"(
function inventory(ui)
	ui:window("A title that is much longer than its window", 280, 180, 3, -5)
	ui:at(-500, -500, -3, 9000)
	ui:columns(1, 1000, 0.01)
	ui:text("á" .. string.rep("long ", 200), {wrap = true, icon = "no such item", value = 5})
	ui:nextColumn() ui:nextColumn()
	ui:grid("g", {"Wood", "nothing"}, 100) ui:list("l", {{text = "x", value = "y", icon = "?"}}) ui:button("b", "x") ui:toggle("t", "x") ui:field("f") ui:bar(0/0 ~= 0 and 5 or 1)
	ui:tabs("tabs", {"one", "two"}) ui:key("exit", "x") ui:separator() ui:icon("") ui:space(-5000)
	ui:panel(200, 100, 9000, 9000, 0xFF0000, 0.5) ui:text("Outside", {center = true, shadow = true}) ui:text("")
end)");
	open(new PlayerInvDisplay(Game::player));
	CHECK(instanceOf<ModScreen>(Game::getDisplay()));
	press({"cursor-down", "cursor-right", "cursor-up", "cursor-left", "page-up", "select"});
	Renderer::render();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	Game::setDisplay(nullptr);
}

TEST(only_the_first_mod_shows_a_screen) {
	start("");
	fs::remove_all(modsFolder());
	install("a", "function inventory(ui) ui:setText('out', 'a') if fail then error('x') end fail = true end");
	install("b", "function inventory(ui) ui:setText('out', 'b') end");
	install("c", "", 2);
	ContentMods::reloadAll();
	CHECK(ContentMods::getAll()->get(2)->error.contains(u"needs \"api\" 3"_s));
	CHECK_EQUAL(ModInterface::describeConflicts(ContentMods::getAll()->get(0)), u""_s);
	CHECK_EQUAL(ModInterface::describeConflicts(ContentMods::getAll()->get(1)), u"Test: inventory"_s);
	CHECK_EQUAL(ModInterface::describeConflicts(ContentMods::getAll()->get(2)), u""_s);
	Game::setDisplay(new PlayerInvDisplay(Game::player));
	Updater::tick();
	CHECK_EQUAL(out(), std::string("a"));
	Updater::tick();
	Updater::tick();
	CHECK_EQUAL(out(), std::string("b"));
	Game::setDisplay(nullptr);
}

TEST(mod_screens_use_the_inventory) {
	start(R"(
function inventory(ui, player)
	ui:window("Bag", 8, 4, 272, 160)
	local i = ui:grid("grid", (function() local cells = {} for n, item in player:items() do cells[n] = item.name end return cells end)(), 9) or 1
	if ui:activated("grid") then player:hold(i) end
	if ui:key("drop-one", "Drop") then player:drop(i) end
	if ui:pressed("drop-stack") then player:drop(i, true) end
	if ui:pressed("D") then result = `{player:delete(i)} {player:take("Wood")} {player:hold(99)} {player:drop(99)}` end
	ui:setText("out", `{i} {result} {if player.held then player.held.title else "-"} {player.stamina}/{player.maxStamina} {player.isHost}`)
end)");
	give("Wood", 5);
	give("Torch", 2);
	give("Rock Sword");
	open(new PlayerInvDisplay(Game::player));
	press({"drop-one"});
	CHECK_EQUAL(count(inventory(), "Wood"), 4);
	press({"drop-stack"});
	CHECK_EQUAL(count(inventory(), "Wood"), 0);
	press({"cursor-right", "select"});
	CHECK_EQUAL(Game::player->activeItem->getName(), u"Rock Sword"_s);
	CHECK_EQUAL(out(), std::string("1 nil Rock Sword 10/10 true")); // The selection stays inside.
	press({"select"}); // Exchanges what is held
	CHECK_EQUAL(Game::player->activeItem->getName(), u"Torch"_s);
	CHECK_EQUAL(count(inventory(), "Rock Sword"), 1);
	press({"D"});
	CHECK(out().starts_with("1 false false false false"));
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.creative"_s));
	press({"D"});
	CHECK(out().starts_with("1 true true false false"));
	CHECK_EQUAL(count(inventory(), "Wood"), 1);
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));
	Game::setDisplay(nullptr);
}

TEST(scripts_use_items_of_mods_that_they_do_not_need) {
	start("");
	fs::copy(TEST_EXAMPLE_MOD, modsFolder() / "example", fs::copy_options::recursive);
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.creative"_s));
	auto check = [](const char* expected) {
		install("test", R"(
function inventory(ui, player)
	if done then return end
	done = true
	local ruby = ui:describe("example/ruby")
	player:give("example/ruby", 2)
	world.drop("example/ruby", player.level, player.x, player.y)
	ui:setText("out", `{ruby and ruby.title} {player:take("example/ruby")} {player:count("example/ruby")}`)
end)");
		ContentMods::reloadAll();
		open(new PlayerInvDisplay(Game::player));
		CHECK_EQUAL(out(), std::string(expected));
		for (ContentMod* mod : *ContentMods::getAll()) CHECK_EQUAL(mod->error, u""_s);
		Game::setDisplay(nullptr);
	};
	check("Ruby true 3");
	fs::remove_all(modsFolder() / "example");
	check("nil false 0"); // As if there were none of them, because that is no mistake of this mod.
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));

	// A name without a mod, or one of the mod itself, is a mistake.
	for (const char* wrong : {"rubby", "test/ruby"}) {
		install("test", std::string("function inventory(ui) ui:describe('") + wrong + "') end");
		ContentMods::reloadAll();
		open(new PlayerInvDisplay(Game::player));
		CHECK(!ContentMods::getAll()->get(0)->error.isEmpty());
		Game::setDisplay(nullptr);
	}
}

TEST(mod_screens_craft) {
	start(R"(
function crafting(ui, player)
	ui:window("Crafting", 8, 4, 272, 160)
	local names = {}
	for i, recipe in ui:recipes() do names[i] = recipe.title if recipe.name == "Plank" then plank = i end end
	ui:list("list", names, 5)
	local cost = ui:costs(plank)[1]
	if ui:pressed("select") then made = ui:craft(plank) end
	ui:setText("out", `{made} {cost.name} {cost.have}/{cost.need} {ui:craft(1000)}`)
end)");
	give("Wood", 1);
	for (Recipe* recipe : *Recipes::craftRecipes) {
		if (recipe->getProduct()->getName().equals(u"Plank"_s)) CraftingDisplay::unlockRecipe(recipe);
	}
	open(new CraftingDisplay(Recipes::craftRecipes, u"Crafting"_s, Game::player, true));
	CHECK_EQUAL(out(), std::string("nil Wood 1/1 false"));
	press({"select"});
	CHECK(count(inventory(), "Plank") > 0);
	const int planks = count(inventory(), "Plank");
	press({"select"}); // There is no wood left.
	CHECK_EQUAL(count(inventory(), "Plank"), planks);
	CHECK_EQUAL(out(), std::string("false Wood 0/1 false"));
	press({"craft"}); // Closes it, like the original
	CHECK(Game::getDisplay() == nullptr);
}

TEST(mod_screens_use_chests) {
	start(R"(
function chest(ui, player)
	ui:window(ui:chestTitle() or "", 8, 4, 272, 160)
	if ui:pressed("D") then ui:store(1) end
	if ui:pressed("F") then ui:store(1, true) end
	if ui:pressed("G") then ui:takeOut(1, true) end
	if ui:pressed("H") then same = ui:storeSame() end
	ui:setText("out", `{#ui:chestItems()} {same} {ui:store(50)}`)
end)");
	auto* chest = new Chest();
	Game::levels[Game::currentLevel]->add(chest, Game::player->x, Game::player->y);
	give("Wood", 5);
	give("Rock Sword");
	open(new ContainerDisplay(Game::player, chest));
	press({"D"});
	CHECK_EQUAL(count(chest->getInventory(), "Wood"), 1);
	press({"H"});
	CHECK_EQUAL(count(chest->getInventory(), "Wood"), 5);
	CHECK_EQUAL(out(), std::string("1 4 false"));
	press({"F", "G"}); // The sword goes in, the wood comes back.
	CHECK_EQUAL(count(chest->getInventory(), "Rock Sword"), 1);
	CHECK_EQUAL(count(inventory(), "Wood"), 5);
	chest->remove();
	Updater::tick();
	Updater::tick();
	CHECK(Game::getDisplay() == nullptr);
	CHECK_EQUAL(count(inventory(), "Wood"), 5);
}

TEST(mod_screens_show_quests_and_achievements) {
	start(R"(
function inventory(ui)
	ui:window("", 8, 4, 272, 160)
	local quests, achievements, items = ui:quests(), ui:achievements(), ui:allItems("rock sw")
	ui:setText("out", `{quests and #quests > 0 and #quests[1].quests > 0} {#achievements > 5 and achievements[1].title ~= ""} {items[1]} {#ui:describe("Wood").description > 0}`)
	if ui:button("more", "More") then ui:open("more", "hello") end
end
function more(ui, player, text) ui:setText("out", text) if ui:pressed("select") then ui:close() end end)");
	Settings::set(u"quests"_s, box(true));
	open(new PlayerInvDisplay(Game::player));
	CHECK_EQUAL(out(), std::string("true true Rock Sword true"));
	press({"select"});
	CHECK_EQUAL(out(), std::string("hello"));
	press({"select"});
	CHECK_EQUAL(out(), std::string("true true Rock Sword true")); // Back in the first screen
	Settings::set(u"quests"_s, box(false));
	Game::setDisplay(nullptr);
}

using platform::TouchPhase;

namespace {

/** Moves a finger or the mouse to places, with a tick after each. */
void drag(std::initializer_list<std::pair<int, int>> places, bool isMouse = true, bool isSecondButton = false, int ticksAtStart = 1) {
	auto send = [&](TouchPhase phase, std::pair<int, int> place) { Game::getDisplay()->pointer({phase, place.first, place.second, isMouse, isSecondButton}); };
	send(TouchPhase::Down, *places.begin());
	for (int i = 0; i < ticksAtStart; i++) Updater::tick();
	for (auto place : places) {
		send(TouchPhase::Move, place);
		Updater::tick();
	}
	send(TouchPhase::Up, *(places.end() - 1));
	Updater::tick();
}

constexpr const char* DRAG_SCRIPT = R"(
function inventory(ui, player)
	ui:window("", 8, 4, 272, 160)
	local cells = {}
	for i, item in player:items() do cells[i] = {icon = item.name, count = item.count} end
	for i = #cells + 1, 27 do cells[i] = {} end
	local index = ui:grid("bag", cells, 9, 2, {drag = true})
	ui:slot("hand", player.held and player.held.name, "Hand")
	local drop = ui:dropped()
	if drop then last = `{drop.from} {drop.index} {drop.to} {drop.toIndex} {drop.one}` end
	if ui:tapped("bag", "right") then last = `right {ui:tapped("bag", "right")}` end
	if ui:activated("bag") then last = `use {index}` end
	ui:setText("out", `{index} {last}`)
end)";

/** The middle of a cell of the script above. */
std::pair<int, int> cell(int index) { return {16 + 18 * (index % 9) + 8, 12 + 18 * (index / 9) + 8}; }

} // namespace

TEST(mouse_drags_items) {
	start(DRAG_SCRIPT);
	give("Wood", 5);
	give("Torch", 2);
	give("Rock Sword");
	open(new PlayerInvDisplay(Game::player));
	drag({cell(0), cell(1), cell(2)});
	CHECK_EQUAL(out(), std::string("1 bag 1 bag 3 false"));
	drag({cell(1), {24, 58}}); // Below the two rows is the slot.
	CHECK_EQUAL(out(), std::string("2 bag 2 hand nil false"));
	drag({cell(0), {100, 180}}, true, true); // Out of the window, with the right button
	CHECK_EQUAL(out(), std::string("1 bag 1 nil nil true"));
	drag({cell(2), {200, 100}}); // Nothing is there.
	drag({cell(5), cell(1)});     // An empty place
	drag({cell(1), cell(4), cell(1)}); // Back to where it was
	CHECK(out().ends_with("bag 1 nil nil true"));
	drag({cell(1), cell(1)}); // A click, after the mouse selected it
	CHECK_EQUAL(out(), std::string("2 use 2"));
	drag({cell(2), cell(2)}, true, true);
	CHECK_EQUAL(out(), std::string("3 right 3"));
	Game::getDisplay()->pointer({TouchPhase::Move, cell(0).first, cell(0).second, true});
	Updater::tick();
	CHECK_EQUAL(out(), std::string("1 right 3"));
	Game::setDisplay(nullptr);
}

TEST(fingers_scroll_or_drag_items) {
	start(DRAG_SCRIPT);
	give("Wood", 5);
	open(new PlayerInvDisplay(Game::player));
	drag({cell(0), {cell(0).first, cell(0).second - 18}}, false); // The part has three rows and shows two.
	CHECK_EQUAL(out(), std::string("10 nil"));
	drag({cell(0), {cell(0).first, cell(0).second + 18}}, false);
	drag({cell(0), cell(3)}, false, false, 20); // The finger rested before.
	CHECK_EQUAL(out(), std::string("1 bag 1 bag 4 false"));
	Game::setDisplay(nullptr);
}

TEST(items_that_change_are_not_dropped) {
	start(DRAG_SCRIPT);
	give("Wood", 5);
	give("Torch", 2);
	open(new PlayerInvDisplay(Game::player));
	Game::getDisplay()->pointer({TouchPhase::Down, cell(0).first, cell(0).second, true});
	Game::getDisplay()->pointer({TouchPhase::Move, cell(3).first, cell(3).second, true});
	Updater::tick();
	inventory()->remove(0); // Now the torch is there.
	Updater::tick();
	Game::getDisplay()->pointer({TouchPhase::Up, cell(3).first, cell(3).second, true});
	Updater::tick();
	CHECK_EQUAL(out(), std::string("1 nil"));
	Game::setDisplay(nullptr);
}

TEST(mods_arrange_the_inventory_and_armor) {
	start(R"(
function inventory(ui, player)
	ui:window("", 8, 4, 272, 160)
	if ui:pressed("D") then player:swap(1, 3) end
	if ui:pressed("F") then player:sort("name") end
	if ui:pressed("G") then player:sort("kind") end
	if ui:pressed("H") then result = player:wear(1) end
	if ui:pressed("J") then result = player:takeOff() end
	if ui:pressed("K") then player:hold(2) end
	local names = {}
	for i, item in player:items() do names[i] = item.name .. (if item.durability and item.kind == "armor" then "*" else "") end
	ui:setText("out", `{table.concat(names, ",")} {result}`)
	ui:text("x")
end)");
	give("Wood", 5);
	give("Torch", 2);
	give("Rock Sword");
	open(new PlayerInvDisplay(Game::player));
	press({"D"});
	CHECK_EQUAL(out(), std::string("Rock Sword,Torch,Wood nil"));
	press({"K", "D"}); // Two places are left.
	CHECK_EQUAL(out(), std::string("Rock Sword,Wood nil"));
	press({"K"}); // What was held takes the place of the other.
	CHECK_EQUAL(out(), std::string("Rock Sword,Torch nil"));
	press({"F"});
	give("Wood", 1);
	press({"G"});
	CHECK_EQUAL(out(), std::string("Rock Sword,Wood,Torch nil"));

	inventory()->clearInv();
	give("Iron Armor", 2);
	press({"H"});
	CHECK_EQUAL(out(), std::string("Iron Armor true"));
	CHECK_EQUAL(Game::player->armor, 50);
	CHECK_EQUAL(Game::player->stamina, 1);
	Game::player->armor = 20;
	press({"J"});
	CHECK_EQUAL(out(), std::string("Iron Armor,Iron Armor* true")); // The one with damage is not on the stack.
	CHECK(Game::player->curArmor == nullptr);
	String saved = inventory()->getItemData();
	CHECK_EQUAL(saved, u"Iron Armor_1:Iron Armor_1~20"_s);
	inventory()->updateInv(saved);
	CHECK_EQUAL(inventory()->getItemData(), saved);
	press({"D"});
	inventory()->swap(0, 1);
	Game::player->stamina = 10;
	press({"H"});
	CHECK_EQUAL(Game::player->armor, 20);
	Game::player->stamina = 10;
	press({"H"}); // The new one takes its place.
	CHECK_EQUAL(Game::player->armor, 50);
	CHECK_EQUAL(inventory()->getItemData(), u"Iron Armor_1~20"_s);
	Game::player->stamina = 0;
	press({"H"}); // Without stamina, all stays as it was.
	CHECK_EQUAL(out(), std::string("Iron Armor* false"));
	CHECK_EQUAL(Game::player->armor, 50);
	inventory()->updateInv(u"Iron Armor_1~x:Iron Armor_3~999:Wood_2~4"_s); // Damaged
	CHECK_EQUAL(inventory()->count(Items::get(u"Wood"_s)), 2);
	Game::setDisplay(nullptr);
}

TEST(status_display_can_be_tapped) {
	start(R"(
function hud(ui, player)
	ui:at(8, 100, 100, 20)
	ui:grid("bar", {"Wood", "Torch"}, 6, 1)
	local index = ui:tapped("bar")
	if index then player:hold(index) end
end)");
	give("Wood", 5);
	give("Torch", 2);
	Updater::tick();
	Updater::tick();
	CHECK(!ModInterface::tapHud(200, 105));
	CHECK(ModInterface::tapHud(8 + 20, 105));
	Updater::tick();
	CHECK_EQUAL(Game::player->activeItem->getName(), u"Torch"_s);
	Updater::tick();
	CHECK_EQUAL(inventory()->invSize(), 1); // Only once
}
