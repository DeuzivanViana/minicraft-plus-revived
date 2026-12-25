#pragma once

#include "minicraft/mod/ContentMod.h"
#include "minicraft/multiplayer/Message.h"
#include "platform/Image.h"
#include "runtime/Runtime.h"

#include <memory>

namespace platform {
class SecureConnection;
}

namespace minicraft {

class Action;
class Display;
class InputHandler;
class Player;
class PlayerInterface;
class Screen;
class SignDisplayMenu;

/** The values of the files of a guest. */
class GuestSave : public Object {
public:
	/** Null if the guest is dead. What it had is in the chest where it died. */
	ArrayList<String>* player = nullptr;
	ArrayList<String>* inventory = nullptr;
};

/**
 * A player on another device. The game keeps much about its player in static fields, so a guest has its own values of them, and
 * `PlayerScope` puts them in place while the game does something for this guest.
 */
class Guest : public Object {
	friend class PlayerScope;

	struct Network; // Not an object of the garbage collector
	Network* network;
	class Upload;
	ArrayList<Upload*>* uploads; // Sounds that the guest gets

	// What is exchanged with the static fields
	Player* player = nullptr;
	InputHandler* input = nullptr;
	Display* currentDisplay = nullptr;
	ArrayDeque<Display*>* displayQuery;
	int currentLevel = 3;
	List<String>* notifications;
	int notetick = 0;
	bool updateNoteTick = false;
	int playerDeadTime = 0;
	int pendingLevelChange = 0;
	Action* onChangeAction = nullptr;
	Screen* screen = nullptr;
	platform::Image* image = nullptr;
	int topRightInset = 0;
	bool showDebugInfo = false;
	SignDisplayMenu* signDisplayMenu = nullptr;
	int potionRenderOffset = 0;
	int extraHealth = 0;
	PlayerInterface* interface = nullptr;
	ArrayList<ContentMod::Key*>* modKeys = nullptr; // Those that the guest knows, in the order of their bits
	int keysVersion = 0;

	String name;
	bool joined = false;
	int left = 0, right = 0, topRight = 0; // What the touch buttons cover
	uint64_t down = 0;                     // The actions
	Display* sentDisplay = nullptr;
	int displayNumber = 0;

	void exchange();
	void receive();
	void handle(const std::vector<uint8_t>& message);
	void join(MessageReader& reader);
	void enterWorld(GuestSave* save);
	void setView(MessageReader& reader);
	void sendKeys();
	void setActions(uint64_t down, uint64_t clicked);
	void tap(int x, int y);
	void sendFrame();
	/** Sends the next part of a sound of a mod. */
	void sendUploads();

public:
	const int place; // From 1
	String id;       // The name of its folder in the world

	Guest(std::unique_ptr<platform::SecureConnection> connection, int place);

	bool isJoined() { return joined; }
	bool isConnected();
	String getName() { return name; }
	String getId() { return id; }
	/** Its player, unless the scope of this guest is active. */
	Player* getPlayer() { return player; }

	/** Does what the game does for the player of this device in each tick. */
	void tick();
	void render();
	void playSound(String sound);
	/** Takes the player out of the world and closes the connection. */
	void leave(RefusalReason reason);
	GuestSave* save();
};

/** While it exists, the static fields belong to this guest, or to the player of this device if it is null. */
class PlayerScope {
	Guest* previous;

public:
	explicit PlayerScope(Guest* guest);
	~PlayerScope();
	PlayerScope(const PlayerScope&) = delete;
};

} // namespace minicraft
