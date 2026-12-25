#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/ChunkWaitDisplay.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** Messages and commands of one player. What needs a guest is in MultiplayerTest. */

namespace {

fs::path modFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods/test"; }

void write(const fs::path& path, const std::string& content) {
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << content;
}

ContentMod* load(const std::string& commands, const std::string& script, int api = 3) {
	fs::remove_all(modFolder());
	write(modFolder() / "mod.json", R"({"api": )" + std::to_string(api) + R"(, "id": "test", "name": "Test", "version": "1"})");
	write(modFolder() / "commands.json", commands);
	write(modFolder() / "scripts/main.luau", script);
	ContentMods::reloadAll();
	return ContentMods::getAll()->get(0);
}

void start() {
	test::createWorld(u"Chat"_s);
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
}

/** Without the limit for the time between messages */
void submit(const String& text) {
	PlayerInterface::current->messageTimes->clear();
	Updater::tick();
	Chat::submit(text);
}

std::string last() {
	ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
	return messages->isEmpty() ? "" : messages->get(messages->size() - 1)->text.toUtf8();
}

} // namespace

TEST(chat_messages_are_harmless) {
	start();
	Chat::submit(u"  Ol\u00e1\n\u00a7m\u202eu\u200bn\bdo \xD83D\xDE00 "_s);
	CHECK_EQUAL(last(), std::string("Ol\u00e1mundo"));
	CHECK_EQUAL(PlayerInterface::current->messages->get(0)->name, u"Player"_s);
	submit(u"\u200b \n"_s);
	CHECK_EQUAL(PlayerInterface::current->messages->size(), 1);
	submit(String::fromUtf8(std::string(5000, 'x')));
	CHECK_EQUAL(last().size(), size_t(Chat::MAX_LENGTH));
	PlayerInterface::current->messageTimes->clear();
	for (int i = 0; i < 20; i++) Chat::submit(u"flood"_s);
	CHECK_EQUAL(last(), std::string("You write too fast. Wait a moment."));
	CHECK_EQUAL(PlayerInterface::current->messages->size(), 2 + Chat::MESSAGES + 1);
	for (int i = 0; i < 200; i++) submit(u"more"_s);
	CHECK_EQUAL(PlayerInterface::current->messages->size(), Chat::MAX_MESSAGES);
	test::createWorld(u"Other"_s);
	CHECK_EQUAL(PlayerInterface::current->messages->size(), 0);
}

TEST(commands_are_checked_by_the_game) {
	start();
	CHECK_EQUAL(load(R"([{"name": "say", "usage": "<words>", "script": "main"}, {"name": "gift", "cheat": true, "script": "main"},
		{"name": "bad", "script": "main"}, {"name": "deep", "script": "main"}])", R"(
function say(player, words, text) if #words == 0 then return false end return `{#words} {words[1]} {text}` end
function gift(player, words) player:give(words[1], tonumber(words[2])) end
function deep(player) player:submit("/say x") end
function bad() error("oops") end)")->error, u""_s);
	submit(u"/say  Hello   you "_s);
	CHECK_EQUAL(last(), std::string("2 Hello Hello   you"));
	submit(u"/say"_s);
	CHECK_EQUAL(last(), std::string("Usage: /say <words>"));
	submit(u"/nothing"_s);
	CHECK_EQUAL(last(), std::string("There is no command /nothing"));
	submit(u"/"_s);
	submit(u"/deep"_s);
	CHECK_EQUAL(last(), std::string("/say x failed"));
	submit(u"/gift Torch 3"_s);
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Torch"_s)), 3);
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.score"_s));
	submit(u"/gift Torch 3"_s);
	CHECK_EQUAL(last(), std::string("/gift does not work in score mode"));
	CHECK_EQUAL(Game::player->getInventory()->count(Items::get(u"Torch"_s)), 3);
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));
	submit(u"/bad"_s);
	CHECK_EQUAL(last(), std::string("/bad failed"));
	submit(u"/say x"_s); // The scripts of the mod are stopped.
	CHECK_EQUAL(last(), std::string("There is no command /say"));
}

TEST(commands_change_the_world) {
	start();
	load(R"([{"name": "test", "script": "main"}])", R"(
function test(player, words)
	local what = words[1]
	if what == "time" then return `{world.setTime("night")} {world.time()} {world.clock() > 12} {world.setTime("x")}` end
	if what == "mode" then return `{world.setMode("creative")} {world.mode()}` end
	if what == "go" then player:teleport(player.x + 320, player.y) return `{player.homeX}` end
	if what == "summon" then
		local pig = world.summon("pig", player.level, player.x, player.y)
		return `{pig.name} {world.summon("AirWizard", 0, player.x, player.y)} {world.summon("Player", 0, player.x, player.y)} {world.summon("?", 0, player.x, player.y)} {world.seed()}`
	end
	if what == "who" then return `{#world.players()} {world.players()[1] == player} {world.kick(player)} {world.setOperator(player, true)} {player:commands()[1].name}` end
end)");
	submit(u"/test time"_s);
	CHECK_EQUAL(last(), std::string("true night true false"));
	submit(u"/test mode"_s);
	CHECK_EQUAL(last(), std::string("true creative"));
	submit(u"/test summon"_s);
	CHECK(last().starts_with("Pig nil nil nil "));
	submit(u"/test who"_s);
	CHECK_EQUAL(last(), std::string("1 true false false test"));
	const int x = Game::player->x;
	submit(u"/test go"_s);
	CHECK_EQUAL(Game::player->x, x + 320);
	Updater::tick();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	load(R"([{"name": "x", "script": "main"}])", "function x() end function kick(player) end");
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));
}

TEST(wrong_lists_of_commands_are_refused) {
	for (const char* list : {R"([{"name": "Say", "script": "main"}])", R"([{"name": "say"}])", R"([{"name": "other", "script": "main"}])",
			 R"([{"name": "say", "script": "main", "who": "me"}])", R"({"name": "say"})"}) {
		CHECK(load(list, "function say() end")->error.startsWith(u"commands.json"_s));
	}
	CHECK(load(R"([{"name": "say", "script": "main"}])", "function say() end", 2)->error.contains(u"\"api\": 3"_s));
}

TEST(chat_is_kept_with_the_world) {
	start();
	const fs::path file = fs::path(test::worldFolder(u"Chat"_s).toUtf8()) / "mods.json";
	new Save(u"Chat"_s);
	SaveWriter::waitUntilIdle();
	CHECK(!fs::exists(file)); // Nothing to keep
	for (int i = 0; i < 60; i++) submit(u"Olá "_s + i);
	Chat::tell(u"private"_s);
	new Save(u"Chat"_s);
	SaveWriter::waitUntilIdle();
	test::createWorld(u"Empty"_s);
	CHECK_EQUAL(PlayerInterface::current->messages->size(), 0);
	test::loadWorld(u"Chat"_s);
	CHECK_EQUAL(PlayerInterface::current->messages->size(), 50);
	CHECK_EQUAL(last(), std::string("Olá 59"));
	CHECK_EQUAL(PlayerInterface::current->messages->get(0)->name, u"Player"_s);
	const int64_t age = System::currentTimeMillis() - PlayerInterface::current->messages->get(49)->time;
	CHECK(age >= 0 && age < 60'000);
}

TEST(damaged_chat_of_a_world_is_harmless) {
	start();
	submit(u"Hi"_s);
	new Save(u"Chat"_s);
	SaveWriter::waitUntilIdle();
	const fs::path file = fs::path(test::worldFolder(u"Chat"_s).toUtf8()) / "mods.json";
	CHECK(fs::exists(file));
	const std::string forged = R"({"players": {"host": {"operator": 5, "muted": {"x": 1}, "chat": [{"name": "A\n\u00a7mB", "text": "x\ny", "color": -5, "time": 1e300}, {"text": 3}]}}})";
	for (const std::string& content : {std::string("nonsense"), std::string("[]"), std::string(R"({"players": 3})"), std::string(R"({"players": {"host": 3}})"), forged, std::string(5 << 20, ' ')}) {
		write(file, content);
		test::loadWorld(u"Chat"_s);
		for (ChatMessage* message : *PlayerInterface::current->messages) {
			CHECK_EQUAL(message->text, u"xy"_s);
			CHECK_EQUAL(message->name, u"AmB"_s);
			CHECK_EQUAL(message->time, int64_t(0));
		}
	}
}
