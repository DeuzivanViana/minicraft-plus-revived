#pragma once

#include "minicraft/multiplayer/Message.h"
#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

#include <string>

namespace minicraft {

class InputHandler;
class TouchAction;

/** Plays in the world of another device: it shows the pictures of the host and sends it the buttons. */
class Client {
	Client();
	static void handle(const std::vector<uint8_t>& message);
	static void playSound(String name);
	static void readSound(MessageReader& reader);
	static void readFrame(MessageReader& reader);
	static void sendHello();
	static void sendView();
	static void sendActions(uint64_t down, uint64_t clicked);
	static void end(String message);
	/** Sends where the pointer moved to since the last tick. */
	static void sendMovement();

public:
	/** What the host sent last. */
	struct View {
		Array<int> pixels;
		int width = 0;
		bool inMenu = false;
		bool isTyping = false;
		bool usesPointer = false;
		int typingBottom = 0;
		int rowHeight = 8;
		Array<TouchAction*> buttons;
		/** Changes when the host shows another display. Null when it shows none. */
		Object* touchTarget = nullptr;
	};

	/**
	 * Begins to join a world. `getError` tells later if it failed.
	 * @param address An IPv4 address, with a port behind a colon if it is not the usual one
	 */
	static void connect(String address, String code, String name);
	static void disconnect();
	static bool isConnecting();
	static bool isPlaying();
	/** Why the last try to join failed, or null. */
	static String getError();
	static const View& getView();

	/** Goes on with the connection, whatever display is open. */
	static void tick();
	/** Sends what the player presses and types. */
	static void sendInput(InputHandler* input);
	static void sendTap(int x, int y);
	static void sendPointer(const Pointer& pointer);
	static void sendScroll(int rows);
};

} // namespace minicraft
