#include "minicraft/multiplayer/Client.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/ClipboardHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/multiplayer/Actions.h"
#include "minicraft/multiplayer/FrameCodec.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RemoteGameDisplay.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"
#include "platform/SecureConnection.h"

#include <chrono>
#include <optional>
#include <memory>

namespace minicraft {

using platform::SecureConnection;

namespace {

constexpr int MESSAGES_PER_TICK = 64;
constexpr int MAX_BUTTONS = 8;
constexpr auto PING_INTERVAL = std::chrono::seconds(1);

enum class State { Idle, Connecting, Joining, Playing };

/** Not an object of the garbage collector */
struct Session {
	std::unique_ptr<SecureConnection> connection;
	FrameDecoder decoder;
	State state = State::Connecting;
	std::chrono::steady_clock::time_point lastSent {};
	uint64_t down = 0;
	int width = 0, left = 0, right = 0, topRight = 0;
	int displayNumber = -1;
	std::optional<Pointer> movement; // Not sent yet
	std::vector<std::pair<std::u16string, std::u16string>> modKeys; // Their actions and keys
	std::u16string soundName; // The one that is coming
	std::vector<uint8_t> soundBytes;
	size_t allSoundBytes = 0;
	std::u16string wantedSound; // Was played before it was here
	std::chrono::steady_clock::time_point wantedSince {};
};
Session* session = nullptr;
String playerName, error;
Client::View view;
/** The sounds of the mods of the host. Not in the session, because the garbage collector does not look there. */
HashMap<String, Sound*>* hostSounds = nullptr;

String localize(String key) { return Localization::getLocalized(key, Array<Object*>()); }

void send(const MessageWriter& writer) {
	session->connection->send(writer.get());
	session->lastSent = std::chrono::steady_clock::now();
}

String describe(SecureConnection::Error error) {
	switch (error) {
		case SecureConnection::Error::Address: return u"minicraft.multiplayer.error.address"_s;
		case SecureConnection::Error::Unreachable: return u"minicraft.multiplayer.error.unreachable"_s;
		case SecureConnection::Error::Version: return u"minicraft.multiplayer.error.version"_s;
		case SecureConnection::Error::Code: return u"minicraft.multiplayer.error.code"_s;
		default: return u"minicraft.multiplayer.error.lost"_s;
	}
}

String describe(RefusalReason reason) {
	switch (reason) {
		case RefusalReason::Version: return u"minicraft.multiplayer.error.version"_s;
		case RefusalReason::Full: return u"minicraft.multiplayer.error.full"_s;
		case RefusalReason::DamagedSave: return u"minicraft.multiplayer.error.damaged"_s;
		case RefusalReason::Closed: return u"minicraft.multiplayer.error.closed"_s;
		default: return u"minicraft.multiplayer.error.host"_s;
	}
}

} // namespace

void Client::connect(String address, String code, String name) {
	disconnect();
	error = nullptr;
	playerName = name;
	int port = protocol::PORT;
	const int colon = address.indexOf(u":"_s);
	if (colon >= 0) {
		try {
			port = Integer::parseInt(address.substring(colon + 1));
		} catch (NumberFormatException*) {
			port = 0; // Is refused below
		}
		address = address.substring(0, colon);
	}
	session = new Session;
	hostSounds = new HashMap<String, Sound*>();
	session->connection = SecureConnection::connect(
		address.trim().toUtf8(), port, code.trim().toUpperCase().toUtf8(), protocol::VERSION, protocol::MAX_HOST_MESSAGE);
}

void Client::disconnect() {
	if (session == nullptr) return;
	session->connection->close();
	delete session;
	session = nullptr;
	hostSounds = nullptr;
	view = View();
}

bool Client::isConnecting() { return session != nullptr && session->state != State::Playing; }
bool Client::isPlaying() { return session != nullptr && session->state == State::Playing; }
String Client::getError() { return error; }
const Client::View& Client::getView() { return view; }

void Client::end(String message) {
	const bool wasPlaying = isPlaying();
	disconnect();
	error = localize(message);
	if (!wasPlaying) return; // The display to join shows it.
	Game::setDisplay(new TitleDisplay());
	Game::setDisplay(new PopupDisplay(
		new PopupDisplay::PopupConfig(u"minicraft.displays.multiplayer"_s, nullptr, 0), Array<String> {message}));
}

void Client::tick() {
	if (session == nullptr) return;
	try {
		session->connection->update();
		std::vector<uint8_t> message;
		for (int i = 0; i < MESSAGES_PER_TICK && session != nullptr && session->connection->receive(message); i++) handle(message);
	} catch (Throwable* problem) {
		Logging::NETWORK->error(problem, u"The host sent something wrong"_s);
		return end(u"minicraft.multiplayer.error.lost"_s);
	}
	if (session == nullptr) return;
	if (session->connection->isClosed()) return end(describe(session->connection->getError()));
	if (session->state == State::Connecting && session->connection->isOpen()) {
		sendHello();
		session->state = State::Joining;
	}
	if (session->state == State::Playing) {
		if (!platform::Window::hasFocus() || !instanceOf<RemoteGameDisplay>(Game::getDisplay())) sendActions(0, 0);
		sendView();
	}
	if (session->connection->isOpen() && std::chrono::steady_clock::now() - session->lastSent > PING_INTERVAL && session->state == State::Playing) {
		send(MessageWriter(MessageType::Ping));
	}
}

void Client::handle(const std::vector<uint8_t>& message) {
	MessageReader reader(message);
	switch (reader.readType()) {
		case MessageType::Welcome:
			reader.end();
			if (session->state != State::Joining) throw new MessageException(u"A second welcome came"_s);
			session->state = State::Playing;
			Game::setDisplay(new RemoteGameDisplay());
			break;
		case MessageType::Refused: end(describe(static_cast<RefusalReason>(reader.readByte()))); break;
		case MessageType::Frame: readFrame(reader); break;
		case MessageType::Sounds:
			for (int count = reader.readByte(); count > 0; count--) playSound(reader.readText(protocol::MAX_SOUND_NAME));
			reader.end();
			break;
		case MessageType::SoundData: readSound(reader); break;
		case MessageType::Keys: {
			const int count = reader.readByte();
			if (count > actions::MAX_MOD_KEYS) throw new MessageException(u"There are too many keys"_s);
			session->modKeys.clear();
			for (int i = 0; i < count; i++) {
				String action = reader.readText(protocol::MAX_ACTION), key = reader.readText(protocol::MAX_LABEL);
				if (!action.contains(u"/"_s) || !key.matches(u"^[A-Z0-9_-]+$"_s)) throw new MessageException(u"A key has a wrong name"_s);
				session->modKeys.emplace_back(std::u16string(action.data(), static_cast<size_t>(action.length())), std::u16string(key.data(), static_cast<size_t>(key.length())));
			}
			reader.end();
			break;
		}
		default: throw new MessageException(u"An unknown message came"_s);
	}
}

void Client::playSound(String name) {
	if (!name.contains(u"/"_s)) return Sound::play(name);
	if (Sound* sound = hostSounds->get(name)) return sound->play();
	session->wantedSound = std::u16string(name.data(), static_cast<size_t>(name.length()));
	session->wantedSince = std::chrono::steady_clock::now();
}

void Client::readSound(MessageReader& reader) {
	String text = reader.readText(protocol::MAX_SOUND_NAME);
	const std::u16string name(text.data(), static_cast<size_t>(text.length()));
	const int flags = reader.readByte();
	const std::vector<uint8_t> part = reader.readRest();
	std::vector<uint8_t>& bytes = session->soundBytes;
	if (flags & protocol::FIRST_PART) {
		session->soundName = name;
		bytes.clear();
	}
	session->allSoundBytes += part.size();
	if (!text.contains(u"/"_s) || name != session->soundName || bytes.size() + part.size() > protocol::MAX_SOUND_SIZE || session->allSoundBytes > protocol::MAX_SOUND_BYTES) {
		throw new MessageException(u"A sound is wrong"_s);
	}
	bytes.insert(bytes.end(), part.begin(), part.end());
	if (!(flags & protocol::LAST_PART)) return;
	Array<uint8_t> file = newArray<uint8_t>(static_cast<int>(bytes.size()));
	std::copy(bytes.begin(), bytes.end(), file.begin());
	bytes.clear();
	Sound* sound = Sound::read(new platform::ByteStream(file)); // Throws if it is damaged.
	hostSounds->put(text, sound);
	if (session->wantedSound == name && std::chrono::steady_clock::now() - session->wantedSince < std::chrono::seconds(2)) sound->play();
	session->wantedSound.clear();
}

void Client::readFrame(MessageReader& reader) {
	const int flags = reader.readByte();
	view.inMenu = flags & protocol::IN_MENU;
	view.isTyping = flags & protocol::TYPING;
	view.usesPointer = flags & protocol::POINTER;
	const int displayNumber = reader.readByte();
	view.typingBottom = Math::max(0, Math::min(reader.readShort(), Renderer::HEIGHT));
	view.rowHeight = Math::max(1, reader.readByte());
	const int count = reader.readByte();
	if (count > MAX_BUTTONS) throw new MessageException(u"There are too many buttons"_s);
	Array<TouchAction*> buttons = newArray<TouchAction*>(count);
	for (int i = 0; i < count; i++) {
		String label = reader.readText(protocol::MAX_LABEL);
		const uint64_t action = reader.readLong();
		String name = actions::namesOf(action);
		buttons[i] = new TouchAction(label, name == nullptr ? u""_s : name, actions::namesOf(reader.readLong()));
	}
	if (!view.inMenu) {
		view.touchTarget = nullptr;
	} else if (view.touchTarget == nullptr || displayNumber != session->displayNumber) {
		view.touchTarget = box(displayNumber);
	}
	session->displayNumber = displayNumber;
	view.buttons = buttons;

	const int width = reader.readShort();
	if (width < Renderer::WIDTH || width > protocol::MAX_WIDTH) throw new MessageException(u"A picture has a wrong size"_s);
	if (width != view.width) {
		view.pixels = newArray<int>(width * Renderer::HEIGHT);
		view.width = width;
	}
	if (!session->decoder.decode(reader.readRest(), view.pixels.data(), static_cast<size_t>(view.pixels.length))) {
		throw new MessageException(u"A picture is damaged"_s);
	}
}

void Client::sendHello() {
	MessageWriter writer(MessageType::Hello);
	writer.writeText(Game::VERSION->toString(), protocol::MAX_LABEL);
	writer.writeBytes(MultiplayerDisplay::getToken());
	writer.writeText(playerName, protocol::MAX_NAME);
	writer.writeByte(TouchControls::isInUse() ? 1 : 0);
	for (int i = 0; i < actions::LABELED; i++) writer.writeText(Game::input->getMapping(actions::nameOf(i)), protocol::MAX_LABEL);
	const TouchLayout& layout = TouchControls::getLayout();
	session->width = layout.getGameWidth();
	session->left = layout.getGameInsets().left;
	session->right = layout.getGameInsets().right;
	session->topRight = TouchControls::getTopRightInset();
	for (int value : {session->width, session->left, session->right, session->topRight}) writer.writeShort(value);
	send(writer);
}

void Client::sendView() {
	const TouchLayout& layout = TouchControls::getLayout();
	const int width = layout.getGameWidth(), left = layout.getGameInsets().left, right = layout.getGameInsets().right;
	const int topRight = TouchControls::getTopRightInset();
	if (width == session->width && left == session->left && right == session->right && topRight == session->topRight) return;
	session->width = width;
	session->left = left;
	session->right = right;
	session->topRight = topRight;
	MessageWriter writer(MessageType::View);
	for (int value : {width, left, right, topRight}) writer.writeShort(value);
	send(writer);
}

void Client::sendActions(uint64_t down, uint64_t clicked) {
	if (down == session->down && clicked == 0) return;
	session->down = down;
	MessageWriter writer(MessageType::Input);
	writer.writeLong(down);
	writer.writeLong(clicked);
	send(writer);
}

void Client::sendInput(InputHandler* input) {
	if (!isPlaying()) return;
	sendMovement();
	uint64_t down = 0, clicked = 0;
	for (int i = 0; i < actions::COUNT; i++) {
		String name = actions::nameOf(i);
		if (input->inputDown(name)) down |= uint64_t {1} << i;
		if (input->inputPressed(name)) clicked |= uint64_t {1} << i;
	}
	for (size_t i = 0; !view.isTyping && i < session->modKeys.size(); i++) {
		const auto& [action, key] = session->modKeys[i];
		String name(action.data(), static_cast<int>(action.size()));
		if (!input->hasAction(name)) name = String(key.data(), static_cast<int>(key.size())); // This device does not have the mod.
		const uint64_t bit = uint64_t {1} << (actions::FIRST_MOD_KEY + static_cast<int>(i));
		if (input->inputDown(name)) down |= bit;
		if (input->inputPressed(name)) clicked |= bit;
	}
	sendActions(down, clicked);

	if (!view.isTyping) return;
	auto* typed = new StringBuilder();
	for (char16_t c : input->takeTyped().toCharArray()) {
		if ((c >= u' ' && c != u'\x7F') || c == u'\b' || c == u'\n') typed->append(c);
	}
	String text = typed->toString();
	if (input->getMappedKey(u"CTRL-V"_s)->isClicked()) text = text + (new ClipboardHandler())->getClipboardContents();
	if (text.isEmpty()) return;
	MessageWriter writer(MessageType::Text);
	writer.writeText(text, protocol::MAX_TEXT);
	send(writer);
}

void Client::sendTap(int x, int y) {
	if (!isPlaying()) return;
	MessageWriter writer(MessageType::Tap);
	writer.writeShort(x);
	writer.writeShort(y);
	send(writer);
}

static void sendNow(const Pointer& pointer) {
	MessageWriter writer(MessageType::Pointer);
	writer.writeByte(static_cast<int>(pointer.phase));
	writer.writeByte((pointer.isMouse ? protocol::IS_MOUSE : 0) | (pointer.isSecondButton ? protocol::SECOND_BUTTON : 0));
	writer.writeShort(pointer.x);
	writer.writeShort(pointer.y);
	send(writer);
}

void Client::sendPointer(const Pointer& pointer) {
	if (!isPlaying()) return;
	if (pointer.phase == platform::TouchPhase::Move) { // Only the last one of a tick is needed.
		if (view.usesPointer) session->movement = pointer;
		return;
	}
	sendMovement();
	sendNow(pointer);
}

void Client::sendMovement() {
	if (!session->movement) return;
	sendNow(*session->movement);
	session->movement.reset();
}

void Client::sendScroll(int rows) {
	if (!isPlaying()) return;
	MessageWriter writer(MessageType::Scroll);
	writer.writeShort(rows);
	send(writer);
}

} // namespace minicraft
