#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModReload.h"
#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Actions.h"
#include "minicraft/multiplayer/Client.h"
#include "minicraft/multiplayer/FrameCodec.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/multiplayer/Message.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/ModsDisplay.h"
#include "minicraft/screen/PauseDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/TitleDisplay.h"
#include "platform/SecureConnection.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>

using namespace minicraft;
using platform::SecureConnection;

/** Players on other devices in the world of this one. */

namespace {

/** Another device, that only knows the protocol. */
struct Device {
	std::unique_ptr<SecureConnection> connection;
	FrameDecoder decoder;
	std::vector<uint8_t> token;
	std::vector<int32_t> picture;
	int width = 320, flags = 0, pictures = 0, refusal = 0;
	bool welcome = false, saidHello = false;
	String version = Game::VERSION->toString();
	std::vector<std::string> sounds, keys;
	std::string soundName, soundFile;
	bool soundEnded = false;
	std::chrono::steady_clock::time_point lastPing {};

	explicit Device(uint8_t id) : token(protocol::TOKEN_SIZE, id) {
		connection = SecureConnection::connect("127.0.0.1", Host::getPort(), Host::getCode().toUtf8(), protocol::VERSION, protocol::MAX_HOST_MESSAGE);
	}
	void hello() {
		MessageWriter writer(MessageType::Hello);
		writer.writeText(version, protocol::MAX_LABEL);
		writer.writeBytes(token);
		writer.writeText(u"Ana<"_s + static_cast<int>(token[0]), protocol::MAX_NAME);
		writer.writeByte(0);
		for (int i = 0; i < actions::LABELED; i++) writer.writeText(u"KEY"_s + i, protocol::MAX_LABEL);
		for (int value : {width, 0, 0, 0}) writer.writeShort(value);
		connection->send(writer.get());
		saidHello = true;
	}
	void update() {
		connection->update();
		if (connection->isOpen() && !saidHello) hello();
		const auto now = std::chrono::steady_clock::now();
		if (welcome && now - lastPing > std::chrono::seconds(1)) { // Like the game, or the host takes the silence for a lost connection.
			lastPing = now;
			connection->send(MessageWriter(MessageType::Ping).get());
		}
		std::vector<uint8_t> message;
		while (connection->receive(message)) {
			MessageReader reader(message);
			switch (reader.readType()) {
				case MessageType::Welcome: welcome = true; break;
				case MessageType::Refused: refusal = reader.readByte(); break;
				case MessageType::Sounds:
					for (int i = reader.readByte(); i > 0; i--) sounds.push_back(reader.readText(protocol::MAX_SOUND_NAME).toUtf8());
					break;
				case MessageType::SoundData: {
					soundName = reader.readText(protocol::MAX_SOUND_NAME).toUtf8();
					const int flags = reader.readByte();
					CHECK_EQUAL((flags & protocol::FIRST_PART) != 0, soundFile.empty());
					const std::vector<uint8_t> part = reader.readRest();
					soundFile.insert(soundFile.end(), part.begin(), part.end());
					soundEnded = flags & protocol::LAST_PART;
					break;
				}
				case MessageType::Frame: {
					flags = reader.readByte();
					reader.readBytes(4);
					for (int i = reader.readByte(); i > 0; i--) {
						reader.readText(protocol::MAX_LABEL);
						reader.readBytes(16);
					}
					const int newWidth = reader.readShort();
					picture.resize(static_cast<size_t>(newWidth * Renderer::HEIGHT));
					CHECK(decoder.decode(reader.readRest(), picture.data(), picture.size()));
					pictures++;
					break;
				}
				case MessageType::Keys:
					keys.clear();
					for (int i = reader.readByte(); i > 0; i--) {
						keys.push_back(reader.readText(protocol::MAX_ACTION).toUtf8());
						reader.readText(protocol::MAX_LABEL);
					}
					break;
				default: CHECK(false);
			}
		}
	}
	void pressModKey(int index) {
		MessageWriter writer(MessageType::Input);
		writer.writeLong(0);
		writer.writeLong(uint64_t {1} << (actions::FIRST_MOD_KEY + index));
		connection->send(writer.get());
	}
	void point(platform::TouchPhase phase, int x, int y) {
		MessageWriter writer(MessageType::Pointer);
		writer.writeByte(static_cast<int>(phase));
		writer.writeByte(protocol::IS_MOUSE);
		writer.writeShort(x);
		writer.writeShort(y);
		connection->send(writer.get());
	}
	void type(const String& text) {
		MessageWriter writer(MessageType::Text);
		writer.writeText(text, protocol::MAX_TEXT);
		connection->send(writer.get());
	}
	void press(const char16_t* names, bool clicked = true) {
		const uint64_t bits = actions::bitsOf(String(names, static_cast<int>(std::u16string_view(names).size())));
		MessageWriter writer(MessageType::Input);
		writer.writeLong(clicked ? 0 : bits);
		writer.writeLong(clicked ? bits : 0);
		connection->send(writer.get());
	}
};

std::vector<Device*> devices;

void tickUntil(const std::function<bool()>& condition) {
	test::tickUntil([&]() {
		Host::render();
		for (Device* device : devices) device->update();
		return condition();
	});
}

void tickTimes(int count) {
	tickUntil([&]() { return count-- == 0; });
}

/** The player of the guest with this number, from 0 */
Player* guestPlayer(int index = 0) {
	Player* found = nullptr;
	Host::forEachPlayer([&]() {
		if (Host::getCurrentPlace() != 0 && index-- == 0) found = Game::player;
	});
	return found;
}

void inGuest(const std::function<void()>& action) {
	Host::forEachPlayer([&]() {
		if (Host::getCurrentPlace() == 1) action();
	});
}

/** A flat place without creatures, so that nothing disturbs the players. */
void clearPlace(Level* level, Player* player) {
	const int xt = player->x >> 4, yt = player->y >> 4;
	for (int x = xt - 6; x <= xt + 6; x++)
		for (int y = yt - 6; y <= yt + 6; y++) level->setTile(x, y, Tiles::get(u"grass"_s));
	for (Entity* entity : level->getEntityArray())
		if (!instanceOf<Player>(entity)) entity->remove();
}

void startWorld(const String& name) {
	devices.clear();
	test::createWorld(name);
	test::tickUntil([]() { return Game::getDisplay() == nullptr && Game::player->getLevel()->isAreaReady(Game::player->x >> 4, Game::player->y >> 4); });
	clearPlace(Game::levels[3], Game::player);
	CHECK(Host::start(0));
}

void join(Device& device) {
	devices.push_back(&device);
	tickUntil([&]() { return device.welcome && device.pictures > 0 && device.flags == 0; });
}

} // namespace

TEST(guest_walks_and_sees_the_world) {
	startWorld(u"guest walks"_s);
	Device ana(1);
	join(ana);
	CHECK_EQUAL(Host::getNames()->get(0), u"Ana1"_s);
	CHECK_EQUAL(ana.picture.size(), size_t(320 * 192));
	CHECK(ana.picture != std::vector<int32_t>(ana.picture.size(), ana.picture[0]));
	Player* player = guestPlayer();
	CHECK(player != nullptr && player != Game::player);
	const int x = player->x, hostX = Game::player->x, hostY = Game::player->y;
	ana.press(u"MOVE-RIGHT", false);
	tickUntil([&]() { return player->x > x + 20; });
	ana.press(u"", false);
	tickTimes(5);
	const int end = player->x;
	tickTimes(20);
	CHECK_EQUAL(player->x, end);
	CHECK_EQUAL(Game::player->x, hostX);
	CHECK_EQUAL(Game::player->y, hostY);
}

TEST(world_goes_on_while_the_host_is_in_a_menu) {
	startWorld(u"host in menu"_s);
	Device ana(1);
	join(ana);
	Game::setDisplay(new PauseDisplay());
	tickTimes(3);
	const int time = Updater::tickCount, x = guestPlayer()->x;
	ana.press(u"MOVE-RIGHT", false);
	tickUntil([&]() { return guestPlayer()->x > x + 10; });
	CHECK(Updater::tickCount > time);
	CHECK(instanceOf<PauseDisplay>(Game::getDisplay()));
}

TEST(guest_uses_its_own_menus) {
	startWorld(u"guest menus"_s);
	Device ana(1);
	join(ana);
	Game::player->getInventory()->add(Items::get(u"Gem Sword"_s));
	guestPlayer()->getInventory()->add(Items::get(u"Iron Axe"_s));
	ana.press(u"MENU");
	tickUntil([&]() { return ana.flags & protocol::IN_MENU; });
	CHECK(Game::getDisplay() == nullptr);
	ana.press(u"SELECT ATTACK ENTER");
	tickUntil([&]() { return ana.flags == 0; });
	CHECK_EQUAL(guestPlayer()->activeItem->getName(), u"Iron Axe"_s);
	CHECK(Game::player->activeItem == nullptr);
}

TEST(guest_cannot_use_the_keys_of_the_host) {
	for (const char16_t* name : {u"PAUSE", u"QUICKSAVE", u"F3-Y", u"SHIFT-S", u"CTRL-V", u"FULLSCREEN", u"SCREENSHOT", u"ESCAPE"})
		CHECK_EQUAL(actions::bitsOf(String(name, static_cast<int>(std::u16string_view(name).size()))), uint64_t(0));
	startWorld(u"guest keys"_s);
	Device ana(1);
	join(ana);
	inGuest([]() { Game::setDisplay(new PauseDisplay()); }); // As if a mistake let it through
	tickTimes(3);
	inGuest([]() { CHECK(Game::getDisplay() == nullptr); });
	MessageWriter writer(MessageType::Input);
	writer.writeLong(~uint64_t {0});
	writer.writeLong(~uint64_t {0});
	ana.connection->send(writer.get());
	tickTimes(20);
	CHECK(Host::hasGuests());
	CHECK(Game::getDisplay() == nullptr);
}

TEST(guest_is_hurt_dies_and_returns) {
	startWorld(u"guest dies"_s);
	Device ana(1);
	join(ana);
	Player* player = guestPlayer();
	const int health = player->health, hostHealth = Game::player->health;
	player->hurt(player, 3, Direction::NONE);
	tickTimes(2);
	CHECK_EQUAL(player->health, health - 3);
	CHECK_EQUAL(Game::player->health, hostHealth);
	player->health = 0;
	tickUntil([&]() { return ana.flags & protocol::IN_MENU; });
	CHECK(player->isRemoved());
	CHECK(Game::getDisplay() == nullptr && !Game::player->isRemoved());
	ana.press(u"SELECT ATTACK ENTER");
	tickUntil([&]() { return ana.flags == 0 && guestPlayer() != player && !guestPlayer()->isRemoved(); });
	CHECK(guestPlayer()->health > 0);
}

TEST(players_do_not_hurt_each_other) {
	startWorld(u"same side"_s);
	Device ana(1);
	join(ana);
	Player* player = guestPlayer();
	player->x = Game::player->x;
	player->y = Game::player->y + 12;
	const int health = Game::player->health;
	inGuest([]() { Game::player->activeItem = Items::get(u"Gem Sword"_s); });
	ana.press(u"MOVE-UP", false); // Looks at the other one
	tickTimes(30);
	for (int i = 0; i < 5; i++) {
		ana.press(u"ATTACK");
		tickTimes(20);
	}
	CHECK_EQUAL(Game::player->health, health);
}

TEST(night_passes_when_everybody_sleeps) {
	startWorld(u"beds"_s);
	Device ana(1);
	join(ana);
	Updater::changeTimeOfDay(Updater::Time::Night);
	Bed* bed = new Bed();
	Game::levels[3]->add(bed, Game::player->x + 40, Game::player->y + 40);
	tickTimes(2);
	bed->use(Game::player);
	tickTimes(5);
	CHECK(!Bed::sleeping());
	inGuest([&]() { bed->use(Game::player); });
	tickTimes(5);
	CHECK(Bed::sleeping());
	bed->remove(); // The players must still find back.
	Updater::tickCount = Updater::sleepEndTime;
	tickUntil([&]() { return !Bed::sleeping(); });
	tickTimes(2);
	CHECK(!Game::player->isRemoved() && !guestPlayer()->isRemoved());
}

TEST(sleeping_guest_that_leaves_wakes_nobody_and_blocks_nobody) {
	startWorld(u"left in bed"_s);
	Device ana(1);
	join(ana);
	Updater::changeTimeOfDay(Updater::Time::Night);
	Bed* bed = new Bed();
	Game::levels[3]->add(bed, Game::player->x + 40, Game::player->y + 40);
	inGuest([&]() { bed->use(Game::player); });
	tickTimes(3);
	ana.connection->close();
	devices.clear();
	tickUntil([]() { return !Host::hasGuests(); });
	CHECK(!Bed::sleeping());
	bed->use(Game::player);
	CHECK(Bed::sleeping());
}

TEST(chest_belongs_to_one_player_at_a_time) {
	startWorld(u"one chest"_s);
	Device ana(1);
	join(ana);
	Chest* chest = new Chest();
	chest->getInventory()->add(Items::get(u"Gem"_s));
	Game::levels[3]->add(chest, Game::player->x + 40, Game::player->y + 40);
	inGuest([&]() { chest->use(Game::player); });
	tickUntil([&]() { return ana.flags & protocol::IN_MENU; });
	chest->use(Game::player);
	tickTimes(3);
	CHECK(Game::getDisplay() == nullptr);
	ana.press(u"EXIT");
	tickUntil([&]() { return ana.flags == 0; });
	chest->use(Game::player);
	CHECK(Game::getDisplay() != nullptr);
}

TEST(scripts_get_the_guest_that_acts) {
	namespace fs = std::filesystem;
	const fs::path folder = fs::path(Game::gameDir.toUtf8()) / "mods/example";
	fs::create_directories(folder.parent_path());
	fs::copy(TEST_EXAMPLE_MOD, folder, fs::copy_options::recursive);
	ContentMods::loadAll();
	startWorld(u"guest king"_s);
	Device ana(1);
	join(ana);
	Updater::changeTimeOfDay(Updater::Time::Day);
	Player* player = guestPlayer();
	inGuest([]() { Game::player->activeItem = Items::get(u"example/ruby crown_1"_s)->copy(); });
	Game::notifications->clear();
	ana.press(u"ATTACK");
	const String refusal = u"The crown only works at night, on the surface."_s;
	bool told = false;
	tickUntil([&]() {
		inGuest([&]() { told |= Game::notifications->contains(refusal); });
		return told;
	});
	CHECK(!Game::notifications->contains(refusal)); // The host did not ask.
	Updater::changeTimeOfDay(Updater::Time::Night);
	tickTimes(20);
	ana.press(u"ATTACK");
	tickUntil([&]() { return ModCreature::find(player->getLevel(), nullptr) != nullptr; });
	CHECK(player->activeItem == nullptr);
	tickTimes(200);
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	CHECK(Host::hasGuests());
}

/** The last message that a player sees: 0 is the host, and then the guests. */
static std::string lastMessage(int place) {
	std::string found;
	Host::forEachPlayer([&]() {
		ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
		if (Host::getCurrentPlace() == place && !messages->isEmpty()) {
			ChatMessage* message = messages->get(messages->size() - 1);
			found = (message->name == nullptr ? message->text : message->name + u": "_s + message->text).toUtf8();
		}
		PlayerInterface::current->messageTimes->clear();
	});
	return found;
}

TEST(guests_chat_and_use_commands) {
	namespace fs = std::filesystem;
	const fs::path folder = fs::path(Game::gameDir.toUtf8()) / "mods/chat";
	fs::create_directories(folder / "scripts");
	std::ofstream(folder / "mod.json") << R"({"api": 3, "id": "chat", "name": "Chat", "version": "1", "interface": "main", "keys": [{"name": "chat", "key": "T", "title": "Chat"}]})";
	std::ofstream(folder / "commands.json") << R"([{"name": "who", "script": "main"}, {"name": "gift", "who": "operators", "script": "main"},
		{"name": "allow", "who": "host", "script": "main"}, {"name": "kick", "who": "host", "script": "main"}])";
	std::ofstream(folder / "scripts/main.luau") << R"(
function key(ui, player, name) ui:open("chat") end
function chat(ui, player)
	ui:at(8, 170, 200, 20)
	local text = ui:field("text")
	if ui:activated("text") then player:submit(text) ui:close() end
end
local function find(name) for _, player in world.players() do if player.name == name then return player end end error("nobody") end
function who(player) return player.name end
function gift(player) player:give("Torch", 1) end
function allow(player, words) return `{world.setOperator(find(words[1]), true)}` end
function kick(player, words) return `{world.kick(find(words[1]))}` end)";
	ContentMods::loadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	startWorld(u"guest chat"_s);
	Device ana(1), bob(1);
	bob.token[1] = 9; // Another device whose player has the same name
	join(ana);
	join(bob);
	CHECK_EQUAL(Host::getNames()->get(1), u"Ana1 2"_s);
	CHECK_EQUAL(ana.keys.size(), size_t(1));

	auto say = [&](Device& device, const String& text) {
		device.pressModKey(0);
		tickUntil([&]() { return device.flags & protocol::TYPING; });
		CHECK(device.flags & protocol::POINTER);
		device.type(text);
		device.press(u"SELECT");
		tickUntil([&]() { return device.flags == 0; });
	};
	say(ana, u"Olá, pessoal"_s);
	for (int place : {0, 1, 2}) CHECK_EQUAL(lastMessage(place), std::string("Ana1: Olá, pessoal"));
	Chat::submit(u"Hi"_s);
	CHECK_EQUAL(lastMessage(1), std::string("Player: Hi"));
	say(bob, u"/who"_s);
	CHECK_EQUAL(lastMessage(2), std::string("Ana1 2"));
	CHECK_EQUAL(lastMessage(1), std::string("Player: Hi"));

	say(ana, u"/gift"_s);
	CHECK_EQUAL(lastMessage(1), std::string("You may not use /gift. The host can allow it."));
	Chat::submit(u"/allow Ana1"_s);
	CHECK_EQUAL(lastMessage(0), std::string("true"));
	say(ana, u"/gift"_s);
	CHECK_EQUAL(guestPlayer(0)->getInventory()->count(Items::get(u"Torch"_s)), 1);
	CHECK_EQUAL(guestPlayer(1)->getInventory()->count(Items::get(u"Torch"_s)), 0);
	say(ana, u"/kick Ana1"_s); // Never for guests
	CHECK_EQUAL(lastMessage(1), std::string("You may not use /kick. The host can allow it."));
	say(bob, u"/gift"_s);
	CHECK_EQUAL(guestPlayer(1)->getInventory()->count(Items::get(u"Torch"_s)), 0);
	Chat::submit(u"/kick Ana1"_s);
	tickUntil([&]() { return ana.refusal != 0; });
	tickTimes(3);
	CHECK_EQUAL(Host::getNames()->size(), 1);
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);

	ContentMods::setEnabled(ContentMods::getAll()->get(0), false); // The guests learn that the key is gone, and stay.
	CHECK(ModReload::run() == ModReload::Result::Applied);
	tickUntil([&]() { return bob.keys.empty(); });
	bob.pressModKey(0);
	tickTimes(5);
	CHECK_EQUAL(bob.flags, 0);
}

TEST(guests_use_the_interface_mod) {
	namespace fs = std::filesystem;
	const fs::path folder = fs::path(Game::gameDir.toUtf8()) / "mods/interface";
	fs::create_directories(folder.parent_path());
	fs::copy(TEST_INTERFACE_MOD, folder, fs::copy_options::recursive);
	ContentMods::loadAll();
	startWorld(u"guest interface"_s);
	Device ana(1);
	join(ana);
	CHECK_EQUAL(ana.keys.size(), size_t(8));
	auto checkMod = [&]() { CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s); };
	auto open = [&](const char16_t* key) {
		ana.press(key);
		tickUntil([&]() { return ana.flags & protocol::IN_MENU; });
		inGuest([]() { CHECK(instanceOf<ModScreen>(Game::getDisplay())); });
	};
	inGuest([]() {
		Game::player->getInventory()->clearInv();
		Game::player->getInventory()->add(Items::get(u"Torch"_s)->copy());
	});
	open(u"MENU");
	for (int tab = 0; tab < 3; tab++) { // At the third press, the first tab is open again, or it was a tab more.
		ana.press(u"PAGE-DOWN");
		tickTimes(5);
		checkMod();
	}
	ana.press(u"EXIT");
	tickUntil([&]() { return ana.flags == 0; });
	open(u"MENU");
	ana.press(u"SELECT");
	tickUntil([&]() { return ana.flags == 0; });
	CHECK_EQUAL(guestPlayer()->activeItem->getName(), u"Torch"_s);
	CHECK(Game::player->activeItem == nullptr);

	open(u"MENU"); // Drags the torch back from the hand into the bag
	tickTimes(3);
	ana.point(platform::TouchPhase::Down, 24, 102);
	ana.point(platform::TouchPhase::Move, 24, 60);
	ana.point(platform::TouchPhase::Up, 24, 60);
	tickUntil([&]() { return guestPlayer()->activeItem == nullptr; });
	CHECK_EQUAL(guestPlayer()->getInventory()->count(Items::get(u"Torch"_s)), 1);
	checkMod();
	ana.press(u"EXIT");
	tickUntil([&]() { return ana.flags == 0; });

	auto say = [&](const String& text) {
		ana.pressModKey(0);
		tickUntil([&]() { return ana.flags & protocol::TYPING; });
		ana.type(text);
		ana.press(u"SELECT");
		tickUntil([&]() { return ana.flags == 0; });
		checkMod();
	};
	say(u"/list"_s);
	CHECK_EQUAL(lastMessage(1), std::string("2 playing: Player, Ana1"));
	say(u"/give Wood 5"_s);
	CHECK_EQUAL(lastMessage(1), std::string("You may not use /give. The host can allow it."));
	Chat::submit(u"/allow Ana1"_s);
	say(u"/give Wood 5"_s);
	CHECK_EQUAL(guestPlayer()->getInventory()->count(Items::get(u"Wood"_s)), 5);
	say(u"/msg Player hi"_s);
	CHECK_EQUAL(lastMessage(0), std::string("Ana1 to you: hi"));
	say(u"/tp Player"_s);
	CHECK_EQUAL(guestPlayer()->x, Game::player->x);
	Chat::submit(u"/kick Ana1"_s);
	tickUntil([&]() { return ana.refusal != 0; });
	checkMod();
}

TEST(guest_changes_the_level_alone) {
	startWorld(u"two levels"_s);
	Device ana(1);
	join(ana);
	inGuest([]() { World::scheduleLevelChange(-1); });
	tickUntil([&]() { return guestPlayer()->getLevel() == Game::levels[2] && ana.flags == 0; });
	CHECK_EQUAL(Game::currentLevel, 3);
	CHECK(Game::player->getLevel() == Game::levels[3]);
	const auto* before = guestPlayer();
	tickTimes(30);
	CHECK(before == guestPlayer());
}

TEST(distant_players_both_get_land) {
	startWorld(u"far away"_s);
	Device ana(1);
	join(ana);
	Player* player = guestPlayer();
	for (int i = 1; i <= 3; i++) {
		player->x += 16 * 700;
		Game::player->x -= 16 * 700;
		tickUntil([&]() {
			return Game::levels[3]->isAreaReady(player->x >> 4, player->y >> 4) && Game::levels[3]->isAreaReady(Game::player->x >> 4, Game::player->y >> 4);
		});
	}
	tickUntil([&]() { return ana.flags == 0; });
}

TEST(guest_keeps_what_it_had) {
	startWorld(u"guest saved"_s);
	{
		Device ana(1);
		join(ana);
		inGuest([]() { Player::extraHealth = 5; });
		guestPlayer()->getInventory()->add(Items::get(u"Gem Pickaxe"_s));
		guestPlayer()->x += 16;
		const int x = guestPlayer()->x;
		ana.connection->close();
		devices.clear();
		tickUntil([]() { return !Host::hasGuests(); });
		tickTimes(2);
		CHECK_EQUAL(Game::levels[3]->getPlayers().length, 1);
		Device again(1);
		join(again);
		CHECK_EQUAL(guestPlayer()->x, x);
		CHECK_EQUAL(Player::extraHealth, 0);
		inGuest([]() { CHECK_EQUAL(Player::extraHealth, 5); });
		new Save(u"guest saved"_s);
		SaveWriter::waitUntilIdle();
		devices.clear();
	}
	test::loadWorld(u"guest saved"_s);
	CHECK(!Host::isOpen());
	CHECK(Host::start(0));
	Device ana(1), other(2);
	join(ana);
	CHECK_EQUAL(guestPlayer()->getInventory()->count(Items::get(u"Gem Pickaxe"_s)), 1);
	join(other);
	CHECK_EQUAL(guestPlayer(1)->getInventory()->count(Items::get(u"Gem Pickaxe"_s)), 0);
}

TEST(damaged_guest_is_refused_and_kept) {
	startWorld(u"guest damaged"_s);
	namespace fs = std::filesystem;
	Device ana(1);
	const fs::path folder = fs::path(test::worldFolder(u"guest damaged"_s).toUtf8()) / "players" / SecureConnection::fingerprint(ana.token);
	fs::create_directories(folder);
	std::ofstream(folder / "Player.miniplussave") << "2.3.0,nonsense,}";
	std::ofstream(folder / "Inventory.miniplussave") << "";
	devices.push_back(&ana);
	tickUntil([&]() { return ana.refusal != 0; });
	CHECK_EQUAL(ana.refusal, static_cast<int>(RefusalReason::DamagedSave));
	new Save(u"guest damaged"_s);
	SaveWriter::waitUntilIdle();
	CHECK_EQUAL(fs::file_size(folder / "Player.miniplussave"), std::uintmax_t(16));
	CHECK_EQUAL(Game::levels[3]->getPlayers().length, 1);
}

TEST(world_can_be_full_and_guests_can_come_back) {
	startWorld(u"full"_s);
	Device first(1), second(2), third(3), fourth(4);
	join(first);
	join(second);
	join(third);
	devices.push_back(&fourth);
	tickUntil([&]() { return fourth.refusal != 0; });
	CHECK_EQUAL(fourth.refusal, static_cast<int>(RefusalReason::Full));
	CHECK_EQUAL(Host::getNames()->size(), 3);
	Device again(2); // Its first connection was not closed.
	join(again);
	CHECK(second.refusal != 0);
	CHECK_EQUAL(Host::getNames()->size(), 3);
	Host::stop();
	tickUntil([&]() { return first.refusal != 0 && again.refusal != 0 && third.refusal != 0; });
	tickTimes(2);
	CHECK_EQUAL(Game::levels[3]->getPlayers().length, 1);
}

TEST(other_version_of_the_game_is_refused) {
	startWorld(u"other version"_s);
	Device ana(1);
	ana.version = u"1.0.0"_s;
	devices.push_back(&ana);
	tickUntil([&]() { return ana.refusal != 0; });
	CHECK_EQUAL(ana.refusal, static_cast<int>(RefusalReason::Version));
}

TEST(nonsense_of_a_guest_only_ends_its_connection) {
	startWorld(u"nonsense"_s);
	Device good(1);
	join(good);
	std::minstd_rand random(11);
	for (int i = 0; i < 25; i++) {
		Device bad(static_cast<uint8_t>(10 + i));
		if (i % 2 == 0) join(bad);
		else tickUntil([&]() { bad.connection->update(); return bad.connection->isOpen(); });
		for (int j = 0; j < 40; j++) {
			std::vector<uint8_t> message(random() % 60);
			for (uint8_t& byte : message) byte = static_cast<uint8_t>(random());
			if (!message.empty() && j % 4 != 0) message[0] = static_cast<uint8_t>(1 + random() % 7);
			bad.connection->send(message);
		}
		devices = {&good};
		int ticks = 0;
		tickUntil([&]() { bad.connection->update(); return ticks++ > 10; });
		bad.connection->close();
		tickUntil([]() { return Host::getNames()->size() == 1; });
	}
	const int pictures = good.pictures;
	tickUntil([&]() { return good.pictures > pictures + 3; });
}

TEST(quiet_guest_stays) {
	startWorld(u"quiet"_s);
	Device ana(1);
	join(ana);
	const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(11); // Longer than the host waits for a lost device
	tickUntil([&]() { return std::chrono::steady_clock::now() > end; });
	CHECK_EQUAL(Host::getNames()->size(), 1);
}

TEST(sounds_go_to_the_player_they_belong_to) {
	startWorld(u"sounds"_s);
	Device ana(1);
	join(ana);
	ana.sounds.clear();
	CHECK(Host::routeSound(u"select"_s)); // Of the host
	inGuest([]() { CHECK(!Host::routeSound(u"craft"_s)); });
	tickTimes(5);
	CHECK(std::count(ana.sounds.begin(), ana.sounds.end(), "craft") == 1);
	CHECK(std::count(ana.sounds.begin(), ana.sounds.end(), "select") == 0);
}

TEST(guests_get_the_sounds_of_mods) {
	namespace fs = std::filesystem;
	const fs::path folder = fs::path(Game::gameDir.toUtf8()) / "mods/noise";
	fs::create_directories(folder / "sounds");
	std::ofstream(folder / "mod.json") << R"({"api": 4, "id": "noise", "name": "Noise", "version": "1"})";
	std::string bytes("RIFF....WAVEfmt \x10\0\0\0\1\0\1\0\x44\xAC\0\0\x88\x58\1\0\2\0\x10\0data\0\0\2\0", 44);
	bytes.resize(44 + (2 << 16), '\7');
	std::ofstream(folder / "sounds/boom.wav", std::ios::binary) << bytes;
	ContentMods::loadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
	startWorld(u"mod sounds"_s);
	Device ana(1);
	join(ana);
	inGuest([]() { Sound::play(u"noise/boom"_s); });
	tickUntil([&]() { return ana.soundEnded; });
	CHECK_EQUAL(ana.soundName, std::string("noise/boom"));
	CHECK(ana.soundFile == bytes);
	ana.soundEnded = false;
	inGuest([]() { Sound::play(u"noise/boom"_s); });
	tickTimes(20);
	CHECK(!ana.soundEnded); // Only once
	CHECK_EQUAL(std::count(ana.sounds.begin(), ana.sounds.end(), "noise/boom"), 2);
}

TEST(permissions_and_muted_players_are_kept) {
	startWorld(u"kept"_s);
	{
		Device ana(1), bob(2);
		join(ana);
		join(bob);
		inGuest([]() {
			CHECK(Chat::mute(guestPlayer(1)));
			CHECK(!Chat::mute(Game::player));
			CHECK(Chat::hasMuted(guestPlayer(1)));
			PlayerInterface::current->isOperator = true;
		});
		Host::forEachPlayer([]() {
			if (Host::getCurrentPlace() == 2) Chat::submit(u"spam"_s);
		});
		CHECK_EQUAL(lastMessage(0), std::string("Ana2: spam"));
		CHECK_EQUAL(lastMessage(2), std::string("Ana2: spam"));
		inGuest([]() { CHECK(PlayerInterface::current->messages->isEmpty()); });
		Chat::submit(u"hello"_s);
		ana.connection->close(); // What it had is kept until the world is saved.
		tickUntil([]() { return Host::getNames()->size() == 1; });
		new Save(u"kept"_s);
		SaveWriter::waitUntilIdle();
		devices.clear();
	}
	test::loadWorld(u"kept"_s);
	CHECK_EQUAL(lastMessage(0), std::string("Player: hello"));
	CHECK(Host::start(0));
	Device bob(2), ana(1);
	join(bob);
	inGuest([]() { CHECK(!PlayerInterface::current->isOperator); });
	join(ana);
	Host::forEachPlayer([]() {
		if (Host::getCurrentPlace() != 2) return;
		CHECK(PlayerInterface::current->isOperator);
		CHECK_EQUAL(PlayerInterface::current->messages->size(), 1);
		CHECK(Chat::hasMuted(guestPlayer(0)));
		CHECK(Chat::unmute(u"ana2"_s));
		CHECK(!Chat::unmute(u"ana2"_s));
		CHECK(!Chat::hasMuted(guestPlayer(0)));
	});
}

TEST(title_closes_the_world_to_the_network) {
	startWorld(u"to the title"_s);
	Device ana(1);
	join(ana);
	Game::setDisplay(new TitleDisplay());
	tickUntil([&]() { return ana.refusal != 0; });
	CHECK_EQUAL(ana.refusal, static_cast<int>(RefusalReason::Closed));
	CHECK(!Host::isOpen());
}

TEST(guests_are_not_sent_away_by_a_reload_without_a_question) {
	namespace fs = std::filesystem;
	const fs::path mods = fs::path(Game::gameDir.toUtf8()) / "mods";
	fs::remove_all(mods);
	fs::create_directories(mods);
	fs::copy(TEST_EXAMPLE_MOD, mods / "example", fs::copy_options::recursive);
	ContentMods::reloadAll();
	startWorld(u"asked"_s);
	Device ana(1);
	join(ana);
	Level* level = Game::levels[Game::currentLevel];
	Game::setDisplay(new ModsDisplay());
	tickTimes(2);
	ContentMods::setEnabled(ContentMods::getAll()->get(0), false);
	Game::input->setAction(u"EXIT"_s, false, true);
	tickTimes(3);
	CHECK(Host::hasGuests());
	CHECK(Game::levels[Game::currentLevel] == level);
	CHECK(Game::getDisplay() != nullptr && !instanceOf<ModsDisplay>(Game::getDisplay()));
	Game::input->setAction(u"SELECT"_s, false, true); // "Reload now"
	tickUntil([&] { return !Host::hasGuests(); });
	CHECK(Game::levels[Game::currentLevel] != level);
}
