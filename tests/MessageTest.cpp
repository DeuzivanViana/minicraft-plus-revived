#include "TestFramework.h"

#include "minicraft/multiplayer/FrameCodec.h"
#include "minicraft/multiplayer/Message.h"

#include <random>

using namespace minicraft;

/** The messages of the multiplayer, also when somebody sends nonsense. */

TEST(message_is_read_as_written) {
	MessageWriter writer(MessageType::Hello);
	writer.writeShort(-5);
	writer.writeLong(0x8123456789ABCDEFull);
	writer.writeText(u"João ñ"_s, 16);
	writer.writeText(u"12345"_s, 3);
	writer.writeBytes({1, 2, 3});
	MessageReader reader(writer.get());
	CHECK(reader.readType() == MessageType::Hello);
	CHECK_EQUAL(reader.readShort(), -5);
	CHECK(reader.readLong() == 0x8123456789ABCDEFull);
	CHECK_EQUAL(reader.readText(16), u"João ñ"_s);
	CHECK_EQUAL(reader.readText(16), u"123"_s);
	CHECK(reader.readRest() == std::vector<uint8_t>({1, 2, 3}));
	reader.end();
}

template<class F> static bool isRefused(F read) {
	try {
		read();
	} catch (MessageException*) {
		return true;
	}
	return false;
}

TEST(damaged_messages_are_refused) {
	const std::vector<uint8_t> text {0, 5, 0, 65};
	CHECK(isRefused([&] { MessageReader(text).readText(16); }));                          // Shorter than it says
	CHECK(isRefused([&] { MessageReader(text).readText(4); }));                           // Longer than allowed
	CHECK(isRefused([&] { MessageReader(std::vector<uint8_t> {255, 255}).readText(4); })); // Negative length
	CHECK(isRefused([&] { MessageReader(text).readLong(); }));
	CHECK(isRefused([&] { MessageReader(text).readBytes(5); }));
	CHECK(isRefused([&] { MessageReader(text).end(); }));
}

/** A picture with some structure, that moves. */
static std::vector<int32_t> picture(int width, int shift) {
	std::vector<int32_t> pixels(static_cast<size_t>(width) * 192);
	std::minstd_rand random(5);
	std::vector<int32_t> land(1 << 16);
	for (int32_t& color : land) color = static_cast<int32_t>(0xFF000000 | random() % 16 * 0x0F1105);
	for (int y = 0; y < 192; y++)
		for (int x = 0; x < width; x++) pixels[static_cast<size_t>(y * width + x)] = land[static_cast<size_t>((y * 700 + x + shift) & 0xFFFF)];
	return pixels;
}

TEST(pictures_survive_the_compression) {
	FrameEncoder encoder;
	FrameDecoder decoder;
	size_t largest = 0;
	for (int i = 0; i < 20; i++) {
		const std::vector<int32_t> original = picture(i < 10 ? 640 : 288, i * 3); // The window can change its size.
		const std::vector<uint8_t> data = encoder.encode(original.data(), original.size());
		CHECK(!data.empty());
		std::vector<int32_t> decoded(original.size());
		CHECK(decoder.decode(data, decoded.data(), decoded.size()));
		CHECK(decoded == original);
		if (i != 0 && i != 10) largest = std::max(largest, data.size());
	}
	CHECK(largest < 20000); // Noise that only moved is found again in the picture before.
}

TEST(damaged_pictures_are_refused) {
	FrameEncoder encoder;
	const std::vector<int32_t> original = picture(288, 0);
	const std::vector<uint8_t> data = encoder.encode(original.data(), original.size());
	std::vector<int32_t> decoded(original.size() + 1);
	CHECK(!FrameDecoder().decode(data, decoded.data(), original.size() - 1));
	CHECK(!FrameDecoder().decode(data, decoded.data(), original.size() + 1));
	CHECK(!FrameDecoder().decode({}, decoded.data(), original.size()));
	std::minstd_rand random(3);
	FrameDecoder decoder;
	for (int i = 0; i < 500; i++) {
		std::vector<uint8_t> damaged = data;
		for (int j = 0; j < 4; j++) damaged[random() % damaged.size()] = static_cast<uint8_t>(random());
		if (i % 3 == 0) damaged.resize(random() % damaged.size());
		decoder.decode(damaged, decoded.data(), original.size()); // Must not crash
	}
}
