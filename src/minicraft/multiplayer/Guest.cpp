#include "minicraft/multiplayer/Guest.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/WorldNotes.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Actions.h"
#include "minicraft/multiplayer/FrameCodec.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/BookDisplay.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/InfoDisplay.h"
#include "minicraft/screen/LevelTransitionDisplay.h"
#include "minicraft/screen/PlayerDeathDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/SignDisplayMenu.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/util/Logging.h"
#include "platform/SecureConnection.h"

#include <chrono>
#include <string>

namespace minicraft {

using platform::SecureConnection;

namespace {

constexpr int MAX_INSET = 100;
constexpr int MESSAGES_PER_TICK = 32;
constexpr size_t MAX_UNSENT = 96 * 1024; // If more waits, the network is too slow for the next picture.
constexpr auto TIME_PER_FRAME = std::chrono::milliseconds(33);
constexpr size_t MAX_SOUNDS = 16;
constexpr int UPLOAD_SIZE = 16 * 1024; // So much of a sound goes with each picture.

/** What a guest can open. Anything else, such as the settings of the host, is closed at once. */
bool isAllowed(Display* display) {
	if (instanceOf<ModScreen>(display)) {
		Display* original = cast<ModScreen>(display)->getOriginal();
		return original == nullptr || isAllowed(original);
	}
	return instanceOf<PlayerInvDisplay>(display) || instanceOf<CraftingDisplay>(display) || instanceOf<ContainerDisplay>(display)
		   || instanceOf<SignDisplay>(display) || instanceOf<BookDisplay>(display) || instanceOf<InfoDisplay>(display)
		   || instanceOf<PopupDisplay>(display) || instanceOf<PlayerDeathDisplay>(display) || instanceOf<LevelTransitionDisplay>(display)
		   || instanceOf<ChunkWaitDisplay>(display);
}

String cleanName(String name) {
	StringBuilder* clean = new StringBuilder();
	for (char16_t c : name.trim().toCharArray()) {
		if ((c >= u'a' && c <= u'z') || (c >= u'A' && c <= u'Z') || (c >= u'0' && c <= u'9') || c == u' ') clean->append(c);
	}
	return clean->length() == 0 ? u"Player"_s : clean->toString();
}

int clamp(int value, int min, int max) { return Math::max(min, Math::min(value, max)); }

} // namespace

struct Guest::Network {
	std::unique_ptr<SecureConnection> connection;
	FrameEncoder encoder;
	std::chrono::steady_clock::time_point lastFrame {};
	std::vector<std::u16string> sounds;

	std::vector<std::u16string> knownSounds; // Of mods. The guest gets them the first time that they are played.
	int uploadedBytes = 0;
};

class Guest::Upload : public Object {
public:
	String name;
	Array<uint8_t> bytes;
	int sent = 0;
};

Guest::Guest(std::unique_ptr<SecureConnection> connection, int place) : network(new Network), place(place) {
	network->connection = std::move(connection);
	displayQuery = new ArrayDeque<Display*>();
	notifications = new ArrayList<String>();
	interface = new PlayerInterface();
	uploads = new ArrayList<Upload*>();
	modKeys = new ArrayList<ContentMod::Key*>();
}

void Guest::exchange() {
	std::swap(Game::player, player);
	std::swap(Game::input, input);
	std::swap(Game::currentDisplay, currentDisplay);
	std::swap(Game::displayQuery, displayQuery);
	std::swap(Game::currentLevel, currentLevel);
	std::swap(Game::notifications, notifications);
	std::swap(Updater::notetick, notetick);
	std::swap(Updater::updateNoteTick, updateNoteTick);
	std::swap(World::playerDeadTime, playerDeadTime);
	std::swap(World::pendingLevelChange, pendingLevelChange);
	std::swap(World::onChangeAction, onChangeAction);
	std::swap(Renderer::screen, screen);
	std::swap(Renderer::image, image);
	std::swap(Renderer::topRightInset, topRightInset);
	std::swap(Renderer::showDebugInfo, showDebugInfo);
	std::swap(Renderer::signDisplayMenu, signDisplayMenu);
	std::swap(Renderer::potionRenderOffset, potionRenderOffset);
	std::swap(Player::extraHealth, extraHealth);
	std::swap(PlayerInterface::current, interface);
}

bool Guest::isConnected() { return network != nullptr && !network->connection->isClosed(); }

void Guest::receive() {
	if (!isConnected()) return;
	network->connection->update();
	std::vector<uint8_t> message;
	for (int i = 0; i < MESSAGES_PER_TICK && isConnected() && network->connection->receive(message); i++) handle(message);
}

void Guest::handle(const std::vector<uint8_t>& message) {
	MessageReader reader(message);
	const MessageType type = reader.readType();
	if (joined == (type == MessageType::Hello)) throw new MessageException(u"A message came at the wrong time"_s);
	switch (type) {
		case MessageType::Hello: return join(reader);
		case MessageType::View: setView(reader); break;
		case MessageType::Input: {
			const uint64_t newDown = reader.readLong();
			setActions(newDown, reader.readLong());
			break;
		}
		case MessageType::Text:
			for (char16_t c : reader.readText(protocol::MAX_TEXT).toCharArray()) input->keyTyped(c);
			break;
		case MessageType::Tap: {
			const int x = reader.readShort();
			tap(x, reader.readShort());
			break;
		}
		case MessageType::Pointer: {
			const int phase = reader.readByte(), flags = reader.readByte();
			if (phase > static_cast<int>(platform::TouchPhase::Cancel)) throw new MessageException(u"A pointer does something unknown"_s);
			Pointer pointer {static_cast<platform::TouchPhase>(phase), reader.readShort()};
			pointer.y = reader.readShort();
			pointer.isMouse = flags & protocol::IS_MOUSE;
			pointer.isSecondButton = flags & protocol::SECOND_BUTTON;
			PlayerScope scope(this);
			if (Display* display = Game::getDisplay()) display->pointer(pointer);
			else if (pointer.phase == platform::TouchPhase::Down && !pointer.isSecondButton) ModInterface::tapHud(pointer.x, pointer.y);
			break;
		}
		case MessageType::Scroll: {
			const int rows = clamp(reader.readShort(), -20, 20);
			PlayerScope scope(this);
			if (Display* display = Game::getDisplay()) display->scroll(rows);
			break;
		}
		case MessageType::Ping: break;
		default: throw new MessageException(u"An unknown message came"_s);
	}
	reader.end();
}

void Guest::join(MessageReader& reader) {
	if (!reader.readText(protocol::MAX_LABEL).equals(Game::VERSION->toString())) return leave(RefusalReason::Version);
	id = String::fromUtf8(SecureConnection::fingerprint(reader.readBytes(protocol::TOKEN_SIZE)));
	name = cleanName(reader.readText(protocol::MAX_NAME));
	const bool isTouch = reader.readByte() != 0;
	auto* labels = new HashMap<String, String>();
	for (int i = 0; i < actions::LABELED; i++) labels->put(actions::nameOf(i), reader.readText(protocol::MAX_LABEL));
	input = InputHandler::createForGuest(labels, isTouch);
	setView(reader);
	reader.end();

	if (id.isEmpty() || !Host::makeRoom(this)) return leave(RefusalReason::Full);
	name = Host::makeUnique(name);
	try {
		enterWorld(Host::load(id));
	} catch (Throwable* error) { // Its files are kept.
		Logging::SAVELOAD->error(error, u"The player of a guest could not be read"_s);
		return leave(RefusalReason::DamagedSave);
	}
	joined = true;
	network->connection->send(MessageWriter(MessageType::Welcome).get());
	keysVersion = ModInterface::getKeysVersion();
	sendKeys();
	Host::announce(u"minicraft.multiplayer.joined"_s, name);
}

void Guest::enterWorld(GuestSave* save) {
	Player* host = Game::player;
	PlayerScope scope(this);
	WorldNotes::restore(id);
	Player::extraHealth = 0;
	Game::player = new Player(host, Game::input); // Has the same spawn point
	static constexpr int SHIRTS[Host::MAX_GUESTS][3] = {{40, 90, 200}, {190, 50, 50}, {50, 150, 70}};
	const auto& shirt = SHIRTS[(place - 1) % Host::MAX_GUESTS];
	Game::player->shirtColor = Color::get(1, shirt[0], shirt[1], shirt[2]);
	if (save == nullptr || save->player == nullptr) {
		Level* level = Game::levels[Game::currentLevel];
		Game::player->respawn(level);
		level->add(Game::player);
		ModScripts::callWorlds("playerJoined", {ModScripts::toValue(Game::player)});
		return;
	}
	try {
		Load::loadGuest(Game::player, save->player, save->inventory);
	} catch (Throwable* error) {
		if (Game::player->getLevel() != nullptr) Game::player->remove();
		throw;
	}
	ModScripts::callWorlds("playerJoined", {ModScripts::toValue(Game::player)});
}

void Guest::setView(MessageReader& reader) {
	const int width = clamp(reader.readShort(), Renderer::WIDTH, protocol::MAX_WIDTH);
	left = clamp(reader.readShort(), 0, MAX_INSET);
	right = clamp(reader.readShort(), 0, MAX_INSET);
	topRight = clamp(reader.readShort(), 0, MAX_INSET);
	if (image == nullptr || image->getWidth() != width) {
		image = new platform::Image(width, Renderer::HEIGHT);
		screen = new Screen(image);
	}
}

void Guest::sendKeys() {
	modKeys = ModInterface::getKeys();
	while (modKeys->size() > actions::MAX_MOD_KEYS) modKeys->remove(modKeys->size() - 1);
	MessageWriter writer(MessageType::Keys);
	writer.writeByte(modKeys->size());
	for (ContentMod::Key* key : *modKeys) {
		writer.writeText(key->action, protocol::MAX_ACTION);
		writer.writeText(key->key, protocol::MAX_LABEL);
	}
	network->connection->send(writer.get());
}

void Guest::setActions(uint64_t newDown, uint64_t clicked) {
	for (int i = 0; i < actions::COUNT; i++) {
		const uint64_t bit = uint64_t {1} << i;
		if ((newDown | down | clicked) & bit) input->setAction(actions::nameOf(i), (newDown & bit) != 0, (clicked & bit) != 0);
	}
	for (int i = 0; i < modKeys->size(); i++) {
		const uint64_t bit = uint64_t {1} << (actions::FIRST_MOD_KEY + i);
		if ((newDown | down | clicked) & bit) input->setAction(modKeys->get(i)->action, (newDown & bit) != 0, (clicked & bit) != 0);
	}
	down = newDown;
}

void Guest::tap(int x, int y) {
	PlayerScope scope(this);
	Display* display = Game::getDisplay();
	if (display == nullptr && ModInterface::tapHud(x, y)) return;
	const uint64_t bits = actions::bitsOf(display != nullptr ? display->tap(x, y) : TouchControls::getTapAction(y));
	for (int i = 0; i < actions::COUNT; i++) {
		if (bits >> i & 1) Game::input->setAction(actions::nameOf(i), (down >> i & 1) != 0, true);
	}
}

void Guest::tick() {
	receive();
	if (!joined || !isConnected()) return;
	PlayerScope scope(this);
	Updater::updateDisplays();
	if (Updater::updateNoteTick) Updater::notetick++;
	Game::input->tick();
	ModInterface::tick();
	if (Game::currentDisplay != nullptr) {
		Game::player->tick();
		Game::currentDisplay->tick(Game::input);
	} else {
		Updater::openPlayerDisplays();
		Game::player->tick();
	}
	if (Game::getDisplay() != nullptr && !isAllowed(Game::getDisplay())) Game::setDisplay(nullptr);
}

void Guest::render() {
	if (!isConnected()) return;
	SecureConnection& connection = *network->connection;
	if (!network->sounds.empty()) {
		MessageWriter writer(MessageType::Sounds);
		writer.writeByte(static_cast<int>(network->sounds.size()));
		for (const auto& sound : network->sounds) {
			writer.writeText(String::copyOf(sound.data(), static_cast<int>(sound.size())), protocol::MAX_SOUND_NAME);
		}
		connection.send(writer.get());
		network->sounds.clear();
	}
	sendUploads();
	const auto now = std::chrono::steady_clock::now();
	if (joined && now - network->lastFrame >= TIME_PER_FRAME && connection.getUnsentBytes() < MAX_UNSENT) {
		network->lastFrame = now;
		sendFrame();
	}
	connection.update();
}

void Guest::sendFrame() {
	PlayerScope scope(this);
	Renderer::drawView(left, right, topRight);

	Display* display = Game::getDisplay();
	if (display != sentDisplay) {
		sentDisplay = display;
		displayNumber++;
	}
	if (keysVersion != ModInterface::getKeysVersion()) {
		keysVersion = ModInterface::getKeysVersion();
		sendKeys();
	}
	const bool isTyping = display != nullptr && display->isTyping();
	MessageWriter writer(MessageType::Frame);
	writer.writeByte((display != nullptr ? protocol::IN_MENU : 0) | (isTyping ? protocol::TYPING : 0) | (display != nullptr && display->usesPointer() ? protocol::POINTER : 0));
	writer.writeByte(displayNumber);
	writer.writeShort(isTyping ? display->getTypingBottom() : 0);
	writer.writeByte(display != nullptr ? display->getTouchRowHeight() : 8);
	Array<TouchAction*> buttons = display != nullptr ? display->getTouchActions() : newArray<TouchAction*>(0);
	writer.writeByte(buttons.length);
	for (TouchAction* button : buttons) {
		writer.writeText(Localization::getLocalized(button->label, Array<Object*>()), protocol::MAX_LABEL);
		writer.writeLong(actions::bitsOf(button->action));
		writer.writeLong(actions::bitsOf(button->heldAction));
	}
	writer.writeShort(Renderer::image->getWidth());
	Array<int> pixels = Renderer::image->getPixels();
	writer.writeBytes(network->encoder.encode(pixels.data(), static_cast<size_t>(pixels.length)));
	network->connection->send(writer.get());
}

void Guest::playSound(String sound) {
	if (!joined || network->sounds.size() >= MAX_SOUNDS) return;
	const std::u16string name(sound.data(), static_cast<size_t>(sound.length()));
	network->sounds.push_back(name);
	std::vector<std::u16string>& known = network->knownSounds;
	if (!sound.contains(u"/"_s) || std::find(known.begin(), known.end(), name) != known.end()) return;
	known.push_back(name);
	Array<uint8_t> bytes = ContentMods::readSound(sound);
	if (bytes == nullptr || network->uploadedBytes + bytes.length > protocol::MAX_SOUND_BYTES) return;
	network->uploadedBytes += bytes.length;
	auto* upload = new Upload();
	upload->name = sound;
	upload->bytes = bytes;
	uploads->add(upload);
}

void Guest::sendUploads() {
	if (uploads->isEmpty() || network->connection->getUnsentBytes() >= MAX_UNSENT) return;
	Upload* upload = uploads->get(0);
	const int size = Math::min(UPLOAD_SIZE, upload->bytes.length - upload->sent);
	MessageWriter writer(MessageType::SoundData);
	writer.writeText(upload->name, protocol::MAX_SOUND_NAME);
	writer.writeByte((upload->sent == 0 ? protocol::FIRST_PART : 0) | (upload->sent + size == upload->bytes.length ? protocol::LAST_PART : 0));
	writer.writeBytes({upload->bytes.begin() + upload->sent, upload->bytes.begin() + upload->sent + size});
	network->connection->send(writer.get());
	upload->sent += size;
	if (upload->sent == upload->bytes.length) uploads->remove(0);
}

GuestSave* Guest::save() {
	PlayerScope scope(this);
	WorldNotes::keep(id);
	auto* save = new GuestSave();
	Player* saved = Game::player;
	const bool isBetweenLevels = instanceOf<LevelTransitionDisplay>(Game::currentDisplay);
	if (saved->health <= 0 || (saved->isRemoved() && !Bed::inBed(saved) && !isBetweenLevels)) return save;
	save->player = new ArrayList<String>();
	Save::writePlayer(saved, save->player);
	save->player->set(save->player->size() - 1, u"{}"_s); // The unlocked recipes belong to the world.
	save->player->add(0, Game::VERSION->toString());
	save->inventory = new ArrayList<String>();
	Save::writeInventory(saved, save->inventory);
	return save;
}

void Guest::leave(RefusalReason reason) {
	if (network == nullptr) return;
	std::unique_ptr<Network> closing(network);
	if (joined) {
		Host::keep(id, save());
		joined = false;
		{
			PlayerScope scope(this);
			if (Game::currentDisplay != nullptr) Game::currentDisplay->onExit();
			Game::currentDisplay = nullptr;
			Game::displayQuery->clear();
			Player* leaving = Game::player;
			leaving->stopRiding();
			Bed::removePlayer(leaving);
			if (!leaving->isRemoved()) leaving->remove();
		}
		ChunkGenerator::removeFocus(place);
		Host::announce(u"minicraft.multiplayer.left"_s, name);
	}
	network = nullptr;
	MessageWriter writer(MessageType::Refused);
	writer.writeByte(static_cast<int>(reason));
	closing->connection->send(writer.get());
	closing->connection->close();
}

PlayerScope::PlayerScope(Guest* guest) : previous(Host::current) {
	if (previous != nullptr) previous->exchange();
	if (guest != nullptr) guest->exchange();
	Host::current = guest;
}

PlayerScope::~PlayerScope() {
	if (Host::current != nullptr) Host::current->exchange();
	if (previous != nullptr) previous->exchange();
	Host::current = previous;
}

} // namespace minicraft
