#pragma once

#include "minicraft/screen/Display.h"

#include <cstdint>
#include <vector>

namespace minicraft {

class InputEntry;

/** Asks for what is needed to join the world of another device. */
class MultiplayerDisplay : public Display {
	InputEntry* name;
	InputEntry* address;
	InputEntry* code;
	void connect();

public:
	// Saved with the preferences
	static String savedIP;
	static String savedUUID; // Tells the host which player comes back. It is a secret.
	static String savedUsername;

	/** The bytes of `savedUUID`, which is created the first time. */
	static std::vector<uint8_t> getToken();

	MultiplayerDisplay();
	void onExit() override;
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;
};

} // namespace minicraft
