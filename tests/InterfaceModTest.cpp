#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/util/Quest.h"

#include <chrono>
#include <filesystem>

using namespace minicraft;
namespace fs = std::filesystem;

/** The mod in mods/interface, as a player uses it. The parts of its screens are tested in InterfaceTest. */

namespace {

ContentMod* mod() {
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (mod->id.equals(u"interface"_s)) return mod;
	}
	return nullptr;
}

void setMode(const char* name) { Settings::set(u"mode"_s, box(String::fromUtf8(std::string("minicraft.settings.mode.") + name))); }

/** A survival world with an empty inventory, and the mod, alone or next to the example mod. */
void start(bool withExample = false) {
	const fs::path mods = fs::path(Game::gameDir.toUtf8()) / "mods";
	fs::remove_all(mods);
	fs::create_directories(mods);
	fs::copy(TEST_INTERFACE_MOD, mods / "interface", fs::copy_options::recursive);
	if (withExample) fs::copy(TEST_EXAMPLE_MOD, mods / "example", fs::copy_options::recursive);
	test::createWorld(u"Interface"_s);
	setMode("survival");
	Game::player->getInventory()->clearInv();
	Game::player->activeItem = nullptr;
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->size(), withExample ? 2 : 1);
	for (ContentMod* each : *ContentMods::getAll()) CHECK_EQUAL(each->error, u""_s);
	CHECK_EQUAL(mod()->error, u""_s);
}

/** The screens of the game take over when a script fails, so all of these have to stay those of the mod. */
void checkScreen() {
	Renderer::render();
	CHECK_EQUAL(mod()->error, u""_s);
	CHECK(instanceOf<ModScreen>(Game::getDisplay()));
}

void open(Display* display) {
	Game::setDisplay(display);
	Updater::tick();
	Updater::tick();
	checkScreen();
}

void openInventory() { open(new PlayerInvDisplay(Game::player)); }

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
	Updater::tick();
}

UiMemory* memory() { return cast<ModScreen>(Game::getDisplay())->getMemory(); }

void give(const char* name, int count = 1) {
	Item* item = Items::get(String::fromUtf8(name))->copy();
	if (instanceOf<StackableItem>(item)) cast<StackableItem>(item)->count = count;
	Game::player->getInventory()->add(item);
}

int count(const char* name, Inventory* inventory = Game::player->getInventory()) { return inventory->count(Items::get(String::fromUtf8(name))); }

std::string last() {
	ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
	return messages->isEmpty() ? "" : messages->get(messages->size() - 1)->text.toUtf8();
}

/** Uses a command and returns the last message. */
std::string command(const char* text) {
	PlayerInterface::current->messageTimes->clear();
	Updater::tick();
	Chat::submit(String::fromUtf8(text));
	CHECK_EQUAL(mod()->error, u""_s);
	return last();
}

} // namespace

TEST(interface_mod_shows_all_tabs) {
	start();
	Settings::set(u"quests"_s, box(true));
	for (const char* mode : {"survival", "creative"}) {
		setMode(mode);
		openInventory(); // Empty
		for (int tab = 0; tab < 4; tab++) {
			CHECK_EQUAL(memory()->getNumber(u"tabs"_s, 0), tab);
			press({"cursor-down", "cursor-down", "select", "cursor-up"});
			checkScreen();
			press({"page-down"});
			checkScreen();
		}
		CHECK_EQUAL(memory()->getNumber(u"tabs"_s, 0), 0);
		press({"exit"});
		CHECK(Game::getDisplay() == nullptr);
	}
	Settings::set(u"quests"_s, box(false));
	openInventory();
	press({"page-down", "page-down"}); // Without quests, the achievements are next to crafting.
	checkScreen();
	press({"exit"});
}

TEST(interface_mod_lists_quests) {
	start();
	Settings::set(u"quests"_s, box(true));
	QuestsDisplay::resetGameQuests();
	give("Wheat Seeds", 5); // They unlock the first quests.
	test::tickUntil([] {
		for (Quest::QuestSeries* series : *QuestsDisplay::getSeries())
			if (series->isUnlocked()) return true;
		return false;
	});
	open(new QuestsDisplay());
	CHECK_EQUAL(memory()->getNumber(u"tabs"_s, 0), 2);
	CHECK(memory()->has(u"quests"_s));
	press({"cursor-down", "cursor-down"});
	checkScreen();
	press({"exit"});
	CHECK(Game::getDisplay() == nullptr);
}

TEST(interface_mod_moves_items) {
	start();
	give("Wood", 5);
	give("Torch", 2);
	give("Rock Sword");
	openInventory();
	press({"drop-one"});
	CHECK_EQUAL(count("Wood"), 4);
	press({"drop-stack"});
	CHECK_EQUAL(count("Wood"), 0);
	press({"cursor-right", "select"}); // Holds it and closes the window
	CHECK_EQUAL(Game::player->activeItem->getName(), u"Rock Sword"_s);
	CHECK(Game::getDisplay() == nullptr);
	for (int i = 0; i < 3; i++) Updater::tick();
	Renderer::render(); // With the bar for the held tool
	CHECK_EQUAL(mod()->error, u""_s);

	setMode("creative");
	openInventory();
	press({"searcher-bar"});
	type(u"rock sw"_s);
	CHECK(Game::getDisplay()->isTyping());
	press({"select"}); // To what was found
	CHECK(memory()->has(u"all"_s));
	press({"select"});
	checkScreen();
	CHECK_EQUAL(count("Rock Sword"), 1);
	press({"exit"});
}

TEST(interface_mod_crafts) {
	start();
	give("Wood", 2);
	for (Recipe* recipe : *Recipes::craftRecipes) CraftingDisplay::unlockRecipe(recipe);
	open(new CraftingDisplay(Recipes::craftRecipes, u"Crafting"_s, Game::player, true));
	CHECK_EQUAL(memory()->getNumber(u"tabs"_s, 0), 1);
	press({"searcher-bar"});
	type(u"plank"_s);
	press({"select", "select"});
	checkScreen();
	CHECK(count("Plank") > 0);
	CHECK_EQUAL(count("Wood"), 1);
	press({"exit"});

	open(new CraftingDisplay(Recipes::workbenchRecipes, u"minicraft.displays.crafting"_s, Game::player)); // Of a station
	CHECK(!memory()->numbers->containsKey(u"tabs"_s));
	press({"cursor-down", "select", "exit"});
	CHECK_EQUAL(mod()->error, u""_s);
}

TEST(interface_mod_uses_chests) {
	start();
	auto* chest = new Chest();
	Game::levels[Game::currentLevel]->add(chest, Game::player->x, Game::player->y);
	open(new ContainerDisplay(Game::player, chest)); // Both are empty.
	press({"select", "drop-one", "pickup", "cursor-right", "select"});
	checkScreen();
	press({"exit"});
	give("Wood", 5);
	open(new ContainerDisplay(Game::player, chest));
	press({"drop-one"});
	CHECK_EQUAL(count("Wood", chest->getInventory()), 1);
	press({"pickup"}); // What is already there
	CHECK_EQUAL(count("Wood", chest->getInventory()), 5);
	for (int i = 0; i < 8 && !memory()->has(u"stored"_s); i++) press({"cursor-right"});
	press({"select"});
	CHECK_EQUAL(count("Wood"), 5);
	checkScreen();
	press({"exit"});
}

TEST(interface_mod_has_a_chat) {
	start();
	press({"INTERFACE/CHAT"});
	checkScreen();
	type(u"Ol\u00e1"_s);
	press({"select"});
	CHECK_EQUAL(last(), std::string("Ol\u00e1"));
	CHECK(Game::getDisplay() == nullptr);
	Updater::tick();
	Renderer::render(); // The message over the game
	CHECK_EQUAL(mod()->error, u""_s);

	press({"INTERFACE/COMMAND"});
	type(u"he"_s);
	press({"tab"});
	Updater::tick();
	CHECK_EQUAL(memory()->texts->get(u"line"_s), u"/help"_s);
	press({"cursor-up"});
	CHECK_EQUAL(memory()->texts->get(u"line"_s), u"Ol\u00e1"_s);
	press({"cursor-down"});
	CHECK_EQUAL(memory()->texts->get(u"line"_s), u""_s);
	type(u"/give Pla"_s);
	press({"tab"});
	Updater::tick();
	CHECK_EQUAL(memory()->texts->get(u"line"_s), u"/give Player"_s);
	checkScreen();
	press({"exit"});
}

TEST(interface_mod_has_commands) {
	start();
	CHECK(command("/help").starts_with("/help"));
	CHECK(!command("/help give").empty());
	CHECK_EQUAL(command("/help nothing"), std::string("There is no command nothing"));
	CHECK_EQUAL(command("/list"), std::string("1 playing: Player"));
	CHECK_EQUAL(command("/mute Player"), std::string("You cannot mute yourself"));
	CHECK_EQUAL(command("/unmute bob"), std::string("You did not mute bob"));
	CHECK_EQUAL(command("/msg nobody hello"), std::string("Nobody here is called nobody"));
	CHECK_EQUAL(command("/msg Player hello"), std::string("Player to you: hello"));
	CHECK(command("/msg Player").find("<player>") != std::string::npos); // How it is used
	command("/give wood 3");
	command("/give Player Rock Sword");
	CHECK_EQUAL(count("Wood"), 3);
	CHECK_EQUAL(count("Rock Sword"), 1);
	CHECK_EQUAL(command("/give Player nothing 5"), std::string("There is no item nothing"));
	CHECK(command("/give").find("<item>") != std::string::npos);
	command("/time night");
	CHECK(Updater::getTime() == Updater::Time::Night);
	command("/time never");
	Game::player->health = 2;
	command("/heal");
	CHECK_EQUAL(Game::player->health, Player::baseHealth);

	command("/tp 20 30");
	CHECK_EQUAL(Game::player->x, 20 * 16 + 8);
	CHECK_EQUAL(Game::player->y, 30 * 16 + 8);
	command("/tp home");
	command("/tp nobody");
	command("/tp 1e300 0");
	command("/tp nan nan");
	CHECK_EQUAL(command("/spawn Cow 2"), std::string("2 Cow"));
	command("/spawn Player");
	command("/spawn");
	command("/mode creative");
	CHECK(Game::isMode(u"minicraft.settings.mode.creative"_s));
	command("/mode survival");
	CHECK_EQUAL(command("/seed"), "Seed: " + std::to_string(World::getWorldSeed()));
	CHECK_EQUAL(command("/allow Player"), std::string("The host may always use everything"));
	command("/deny");
	CHECK_EQUAL(command("/kick Player"), std::string("The host cannot leave like this"));
	for (const char* strange : {"/give %d+ 5", "/give Player", "/heal (", "/msg", "/help %", "/list 1 2 3", "/give wood 99999999999999999999"}) command(strange);
}

TEST(interface_mod_with_all_items_is_short) {
	start();
	setMode("creative");
	int amount = 0;
	for (Item* item : *Items::getAll()) {
		if (++amount <= 27) Game::player->getInventory()->add(item->copy());
	}
	openInventory();
	const auto begin = std::chrono::steady_clock::now();
	for (int i = 0; i < 100; i++) Updater::tick();
	const double each = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count() / 100;
	checkScreen();
	CHECK(each < 8); // Half of a tick at 60 per second
}

TEST(interface_mod_drags_items) {
	start();
	give("Wood", 5);
	give("Iron Armor");
	give("Torch", 2);
	openInventory();
	using platform::TouchPhase;
	auto drag = [](int fromX, int fromY, int toX, int toY, bool isMouse = true) {
		Game::getDisplay()->pointer({TouchPhase::Down, fromX, fromY, isMouse});
		Updater::tick();
		Game::getDisplay()->pointer({TouchPhase::Move, toX, toY, isMouse});
		Updater::tick();
		Renderer::render();
		Game::getDisplay()->pointer({TouchPhase::Up, toX, toY, isMouse});
		Updater::tick(); // Moves it
		Updater::tick(); // Shows it
		checkScreen();
	};
	auto middleOf = [](const char* id, int index = -1) -> std::pair<int, int> {
		for (UiMemory::Place* place : *memory()->places) {
			if (place->id.equals(String::fromUtf8(id)) && place->index == index) return {place->x + 8, place->y + 8};
		}
		CHECK(false);
		return {};
	};
	auto move = [&](std::pair<int, int> from, std::pair<int, int> to, bool isMouse = true) { drag(from.first, from.second, to.first, to.second, isMouse); };
	Inventory* bag = Game::player->getInventory();
	move(middleOf("bag", 0), middleOf("bag", 2));
	CHECK_EQUAL(bag->get(0)->getName(), u"Torch"_s);
	move(middleOf("bag", 1), middleOf("armor"), false); // With a finger
	CHECK_EQUAL(Game::player->curArmor->getName(), u"Iron Armor"_s);
	CHECK_EQUAL(bag->invSize(), 2);
	Game::player->armor = 30;
	move(middleOf("armor"), middleOf("bag", 5));
	CHECK(Game::player->curArmor == nullptr);
	CHECK_EQUAL(bag->get(2)->getData(), u"Iron Armor_1~30"_s);
	move(middleOf("bag", 1), middleOf("hand"));
	CHECK_EQUAL(Game::player->activeItem->getName(), u"Wood"_s);
	move(middleOf("hand"), middleOf("bag", 0)); // They change places.
	CHECK_EQUAL(Game::player->activeItem->getName(), u"Torch"_s);
	CHECK_EQUAL(count("Wood"), 5);
	move(middleOf("bag", 0), {100, 185}); // To the ground
	CHECK_EQUAL(count("Wood"), 0);
	press({"exit"});

	auto* chest = new Chest();
	Game::levels[Game::currentLevel]->add(chest, Game::player->x, Game::player->y);
	give("Wood", 5);
	open(new ContainerDisplay(Game::player, chest));
	move(middleOf("mine", 1), middleOf("stored", 4));
	CHECK_EQUAL(count("Wood", chest->getInventory()), 5);
	move(middleOf("stored", 0), middleOf("mine", 8));
	CHECK_EQUAL(count("Wood"), 5);
	press({"exit"});

	setMode("creative");
	openInventory();
	move(middleOf("all", 0), middleOf("bag", 9));
	CHECK_EQUAL(bag->invSize(), 3);
	move(middleOf("bag", 0), middleOf("all", 3)); // Deletes it
	CHECK_EQUAL(bag->invSize(), 2);
	press({"exit"});
}

/** Another mod must never break the interface, whatever it adds. */
TEST(interface_mod_works_with_other_mods) {
	start(true);
	setMode("creative");
	openInventory();
	press({"searcher-bar"});
	type(u"ruby"_s);
	press({"select"}); // Goes to the items that were found
	for (int i = 0; i < 12; i++) {
		press({"cursor-right"});
		checkScreen();
	}
	press({"select", "exit"});
	bool taken = false;
	for (int i = 0; i < Game::player->getInventory()->invSize(); i++) taken |= Game::player->getInventory()->get(i)->getName().contains(u"/"_s);
	CHECK(taken);

	// All that the other mod adds, in each tab, with the mode that shows most of it
	setMode("survival");
	int items = 0;
	for (Item* item : *Items::getAll()) {
		if (!item->getName().contains(u"/"_s)) continue;
		items++;
		Game::player->getInventory()->clearInv();
		command(("/give " + item->getName().toUtf8()).c_str());
		CHECK_EQUAL(Game::player->getInventory()->count(item), 1);
		openInventory();
		for (int tab = 0; tab < 4; tab++) {
			press({"cursor-down", "page-down"});
			checkScreen();
		}
		press({"exit"});
	}
	CHECK(items > 3);
	CHECK_EQUAL(command("/spawn example/ruby imp"), std::string("1 example/ruby imp"));
	CHECK_EQUAL(command("/give example/nothing"), std::string("There is no item example/nothing"));
}
