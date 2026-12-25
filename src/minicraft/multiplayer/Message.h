#pragma once

#include "runtime/Runtime.h"

#include <cstdint>
#include <vector>

namespace minicraft {

/** The kinds of messages between a host and its guests. The host runs the game, and a guest is only a screen and buttons. */
enum class MessageType : uint8_t {
	// From the guest
	Hello = 1, // Always the first one
	View,      // The size of its screen
	Input,     // The buttons that are down or were just pressed
	Text,      // What was typed
	Tap,       // A touch in the picture
	Scroll,
	Ping,    // So that the host knows that it is still there
	Pointer, // The mouse, and a finger on a screen that can be dragged

	// From the host
	Welcome = 64,
	Refused,
	Frame, // What the guest sees, and what its touch buttons do
	Sounds,
	Keys,      // Those of the mods of the host
	SoundData, // A part of the file of a sound of a mod
};

/** Why a guest is not or no longer in the world. */
enum class RefusalReason : uint8_t { Version = 1, Full, DamagedSave, Closed, Error };

namespace protocol {
constexpr int PORT = 4225;
constexpr int VERSION = 4; // Has to grow with each change of the messages
constexpr size_t MAX_GUEST_MESSAGE = 4096;
constexpr size_t MAX_HOST_MESSAGE = 1 << 20;
constexpr int MAX_NAME = 16, MAX_TEXT = 256, MAX_LABEL = 40, MAX_ACTION = 60;
constexpr int MAX_WIDTH = 680; // Of a picture. Two of them fit into the memory of the compression.
constexpr int IN_MENU = 1, TYPING = 2, POINTER = 4; // The flags of a frame
constexpr int IS_MOUSE = 1, SECOND_BUTTON = 2; // The flags of a pointer
constexpr int MAX_SOUND_NAME = 80, MAX_SOUND_SIZE = 1 << 20, MAX_SOUND_BYTES = 32 << 20; // The last one is for all together.
constexpr int FIRST_PART = 1, LAST_PART = 2; // The flags of a part of a sound
constexpr size_t TOKEN_SIZE = 16; // Tells a guest that comes back from the others
} // namespace protocol

/** What came from the other side is not a message of this protocol. */
class MessageException : public IOException {
public:
	using IOException::IOException;
};

class MessageWriter {
	std::vector<uint8_t> bytes;

public:
	explicit MessageWriter(MessageType type) { writeByte(static_cast<int>(type)); }
	void writeByte(int value) { bytes.push_back(static_cast<uint8_t>(value)); }
	void writeShort(int value);
	void writeLong(uint64_t value);
	/** Text that is longer than the limit is cut. */
	void writeText(const String& text, int limit);
	void writeBytes(const std::vector<uint8_t>& data) { bytes.insert(bytes.end(), data.begin(), data.end()); }
	const std::vector<uint8_t>& get() const { return bytes; }
};

/** Reads a message, and throws a `MessageException` instead of reading what is not there. */
class MessageReader {
	const std::vector<uint8_t>& bytes;
	size_t position = 0;

	void need(size_t count) const;

public:
	explicit MessageReader(const std::vector<uint8_t>& bytes) : bytes(bytes) {}
	MessageType readType() { return static_cast<MessageType>(readByte()); }
	int readByte();
	/** Between -32768 and 32767 */
	int readShort();
	uint64_t readLong();
	String readText(int limit);
	std::vector<uint8_t> readBytes(size_t count);
	std::vector<uint8_t> readRest() { return readBytes(bytes.size() - position); }
	/** Throws if something is left. */
	void end() const;
};

} // namespace minicraft
