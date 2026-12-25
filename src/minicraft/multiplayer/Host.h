#pragma once

#include "runtime/Runtime.h"

#include <functional>

namespace minicraft {

class Chest;
class Guest;
class GuestSave;
class Level;
class Player;

/**
 * Opens the world of this device to other devices of the local network. The game only runs here, for everybody: guests send their
 * buttons and get back what they see. Without guests nothing in the game changes.
 */
class Host {
	friend class Guest;
	friend class PlayerScope;
	Host();

	/** The guest for which the game does something now */
	static Guest* current;

	static ArrayList<Guest*>* getGuests();
	/** Ends an older connection of the same guest. Returns false if the world is full. */
	static bool makeRoom(Guest* guest);
	/** Tells everybody something about a guest. */
	static void announce(String key, String name);
	/** What this guest had when it left the world, or null if it was never here. */
	static GuestSave* load(String id);
	static void keep(String id, GuestSave* save);

public:
	static constexpr int MAX_GUESTS = 3;

	/** Opens the world. Returns false if the network does not allow it. */
	static bool start(int port);
	/** Says goodbye to the guests and closes the port. */
	static void stop();
	/** Also forgets the saved guests, when another world is opened. */
	static void forgetWorld();
	static bool isOpen();
	static int getPort();
	/** What a guest has to type to join. */
	static String getCode();

	static bool hasGuests();
	/** The names of the guests that are playing. */
	static ArrayList<String>* getNames();
	/** The name of the player of a guest, or null. */
	static String getName(Player* player);
	/** The name of the player of this device. */
	static String getHostName();
	/** Ends the game of a guest, who can come back. Returns false if the player is not one. */
	static bool kick(Player* player);
	/** Changes a name until nobody else has it. */
	static String makeUnique(String name);
	/** The number of players that are alive, with the one of this device. */
	static int getPlayerCount();

	/** The guest for which the game does something now, or null if it is not for a guest. */
	static Guest* getCurrent() { return current; }
	/** 0 for the player of this device, or the place of the current guest. */
	static int getCurrentPlace();
	/** Does something once for each player, whose values are then in the static fields of the game. */
	static void forEachPlayer(const std::function<void()>& action);

	/** Ticks a level. Its sounds are heard by the players in it. */
	static void tickLevel(Level* level);
	/** Ticks the guests, and the levels that were not ticked although somebody is in them. */
	static void tick(Level* tickedLevel);
	/** Sends the guests what they see. */
	static void render();
	/** Sends a sound to the guests that hear it. Returns whether the player of this device hears it too. */
	static bool routeSound(String sound);
	/** Whether a player looks at a menu while the world goes on. */
	static bool isInMenu(Player* player);
	/** Whether a player has this chest open while the world goes on. */
	static bool isInUse(Chest* chest);
	/** Writes the players of all guests that were in this world. */
	static void save(const std::function<void(String filename, List<String>* values)>& write);
};

} // namespace minicraft
