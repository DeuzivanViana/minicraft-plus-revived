#include "minicraft/multiplayer/Message.h"

namespace minicraft {

void MessageWriter::writeShort(int value) {
	writeByte(value >> 8);
	writeByte(value);
}

void MessageWriter::writeLong(uint64_t value) {
	for (int shift = 56; shift >= 0; shift -= 8) writeByte(static_cast<int>(value >> shift & 255));
}

void MessageWriter::writeText(const String& text, int limit) {
	const int length = Math::min(text.length(), limit);
	writeShort(length);
	for (int i = 0; i < length; i++) writeShort(text.charAt(i));
}

void MessageReader::need(size_t count) const {
	if (bytes.size() - position < count) throw new MessageException(u"A message is too short"_s);
}

int MessageReader::readByte() {
	need(1);
	return bytes[position++];
}

int MessageReader::readShort() {
	need(2);
	const int value = bytes[position] << 8 | bytes[position + 1];
	position += 2;
	return static_cast<int16_t>(value);
}

uint64_t MessageReader::readLong() {
	need(8);
	uint64_t value = 0;
	for (int i = 0; i < 8; i++) value = value << 8 | bytes[position++];
	return value;
}

String MessageReader::readText(int limit) {
	const int length = readShort();
	if (length < 0 || length > limit) throw new MessageException(u"A text is too long"_s);
	need(static_cast<size_t>(length) * 2);
	StringBuilder* text = new StringBuilder();
	for (int i = 0; i < length; i++) text->append(static_cast<char16_t>(readShort()));
	return text->toString();
}

std::vector<uint8_t> MessageReader::readBytes(size_t count) {
	need(count);
	const auto start = bytes.begin() + static_cast<std::ptrdiff_t>(position);
	position += count;
	return std::vector<uint8_t>(start, start + static_cast<std::ptrdiff_t>(count));
}

void MessageReader::end() const {
	if (position != bytes.size()) throw new MessageException(u"A message is too long"_s);
}

} // namespace minicraft
