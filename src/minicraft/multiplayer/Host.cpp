#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Host.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/multiplayer/Guest.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/util/Logging.h"
#include "platform/SecureConnection.h"

namespace minicraft {

using platform::SecureListener;

Guest* Host::current = nullptr;

static_assert(ChunkGenerator::MAX_PLAYERS > Host::MAX_GUESTS);

namespace {

SecureListener* listener = nullptr; // Not an object of the garbage collector
ArrayList<Guest*>* guests = nullptr;
/** What the guests of this world had, by their id. It is written together with the world, so that everything is from the same time. */
HashMap<String, GuestSave*>* saves = nullptr;
Level* tickingLevel = nullptr;

/** A failure of one guest must not stop the game of the others. */
template<class F> void protect(Guest* guest, F action) {
	try {
		action();
	} catch (Throwable* error) {
		Logging::NETWORK->error(error, u"A guest was disconnected"_s);
		try {
			guest->leave(RefusalReason::Error);
		} catch (Throwable* second) {
			Logging::NETWORK->error(second, u"A guest could not leave"_s);
		}
	}
}

String getFile(String id, String file) { return u"players/"_s + id + u"/"_s + file; }

} // namespace

ArrayList<Guest*>* Host::getGuests() {
	if (guests == nullptr) guests = new ArrayList<Guest*>();
	return guests;
}

bool Host::start(int port) {
	stop();
	auto opened = std::make_unique<SecureListener>(port, protocol::VERSION, protocol::MAX_GUEST_MESSAGE);
	if (!opened->isOpen()) return false;
	listener = opened.release();
	Logging::NETWORK->info(box(u"The world is open to the local network"_s));
	return true;
}

void Host::stop() {
	for (Guest* guest : *new ArrayList<Guest*>(getGuests())) protect(guest, [&]() { guest->leave(RefusalReason::Closed); });
	getGuests()->clear();
	delete listener;
	listener = nullptr;
}

void Host::forgetWorld() {
	stop();
	saves = new HashMap<String, GuestSave*>();
	PlayerInterface::current = new PlayerInterface();
}

bool Host::isOpen() { return listener != nullptr; }
int Host::getPort() { return isOpen() ? listener->getPort() : 0; }
String Host::getCode() { return isOpen() ? String::fromUtf8(listener->getCode()) : u""_s; }

bool Host::hasGuests() {
	for (Guest* guest : *getGuests()) {
		if (guest->isJoined()) return true;
	}
	return false;
}

ArrayList<String>* Host::getNames() {
	auto* names = new ArrayList<String>();
	for (Guest* guest : *getGuests()) {
		if (guest->isJoined()) names->add(guest->getName());
	}
	return names;
}

String Host::getName(Player* player) {
	for (Guest* guest : *getGuests()) {
		if (guest->isJoined() && player == (guest == current ? Game::player : guest->getPlayer())) return guest->getName();
	}
	return nullptr;
}

String Host::getHostName() {
	String name = MultiplayerDisplay::savedUsername == nullptr ? u""_s : MultiplayerDisplay::savedUsername.trim();
	return name.isEmpty() ? u"Player"_s : name;
}

String Host::makeUnique(String name) {
	ArrayList<String>* names = getNames();
	names->add(getHostName());
	String unique = name;
	for (int i = 2;; i++) {
		bool taken = false;
		for (String other : *names) taken |= other.equalsIgnoreCase(unique);
		if (!taken) return unique;
		String number = u" "_s + i;
		unique = (name.length() + number.length() > protocol::MAX_NAME ? name.substring(0, protocol::MAX_NAME - number.length()) : name) + number;
	}
}

bool Host::kick(Player* player) {
	for (Guest* guest : *new ArrayList<Guest*>(getGuests())) {
		if (guest == current || !guest->isJoined() || guest->getPlayer() != player) continue;
		guest->leave(RefusalReason::Closed);
		return true;
	}
	return false;
}

int Host::getPlayerCount() {
	int count = 0;
	forEachPlayer([&]() {
		if (Game::player != nullptr && (!Game::player->isRemoved() || Bed::inBed(Game::player))) count++;
	});
	return count;
}

int Host::getCurrentPlace() { return current == nullptr ? 0 : current->place; }

void Host::forEachPlayer(const std::function<void()>& action) {
	{
		PlayerScope scope(nullptr);
		action();
	}
	for (Guest* guest : *getGuests()) {
		if (!guest->isJoined()) continue;
		PlayerScope scope(guest);
		action();
	}
}

void Host::tickLevel(Level* level) {
	tickingLevel = level;
	Finally end([]() { tickingLevel = nullptr; });
	level->tick(true);
}

void Host::tick(Level* tickedLevel) {
	if (!isOpen()) return;
	listener->update();
	if (getGuests()->size() < MAX_GUESTS + 1) { // One more, to tell it that the world is full or that it replaces its old connection
		if (auto connection = listener->accept()) {
			int place = 1;
			for (int i = 0; i < getGuests()->size(); i++) {
				if (getGuests()->get(i)->place == place) {
					place++;
					i = -1;
				}
			}
			getGuests()->add(new Guest(std::move(connection), place));
		}
	}
	for (Guest* guest : *new ArrayList<Guest*>(getGuests())) {
		protect(guest, [&]() { guest->tick(); });
		if (!guest->isConnected()) {
			protect(guest, [&]() { guest->leave(RefusalReason::Closed); });
			getGuests()->removeElement(guest);
		}
	}
	if (!hasGuests()) return;

	auto* levels = new ArrayList<Level*>();
	forEachPlayer([&]() {
		Level* level = Game::levels[Game::currentLevel];
		if (level != nullptr && level != tickedLevel && !levels->contains(level)) levels->add(level);
	});
	for (Level* level : *levels) tickLevel(level);
	if (tickedLevel == nullptr) Tile::tickCount++;
}

void Host::render() {
	for (Guest* guest : *getGuests()) protect(guest, [&]() { guest->render(); });
}

bool Host::routeSound(String sound) {
	if (current != nullptr) {
		current->playSound(sound);
		return false;
	}
	if (tickingLevel == nullptr || !hasGuests()) return true;
	for (Guest* guest : *getGuests()) {
		if (guest->isJoined() && guest->getPlayer()->getLevel() == tickingLevel) guest->playSound(sound);
	}
	return Game::levels[Game::currentLevel] == tickingLevel;
}

bool Host::isInMenu(Player* player) {
	bool found = false;
	if (hasGuests()) forEachPlayer([&]() { found |= Game::player == player && Game::getDisplay() != nullptr; });
	return found;
}

bool Host::isInUse(Chest* chest) {
	bool found = false;
	if (hasGuests()) {
		forEachPlayer([&]() {
			for (Display* display : *Game::displayQuery) {
				found |= instanceOf<ContainerDisplay>(display) && cast<ContainerDisplay>(display)->getChest() == chest;
				found |= instanceOf<ModScreen>(display) && cast<ModScreen>(display)->getChest() == chest;
			}
		});
	}
	return found;
}

void Host::announce(String key, String name) { Updater::notifyAll(Localization::getLocalized(key, Array<Object*> {box(name)})); }

bool Host::makeRoom(Guest* newGuest) {
	int others = 0;
	for (Guest* guest : *getGuests()) {
		if (guest == newGuest || !guest->isJoined()) continue;
		if (guest->id.equals(newGuest->id)) guest->leave(RefusalReason::Closed); // It is back before the end was noticed.
		else others++;
	}
	return others < MAX_GUESTS;
}

GuestSave* Host::load(String id) {
	if (saves->containsKey(id)) return saves->get(id);
	SaveWriter::waitUntilIdle();
	String folder = Game::gameDir + u"/saves/"_s + WorldSelectDisplay::getWorldName() + u"/"_s;
	auto* save = new GuestSave();
	save->player = Load::readWorldFile(folder + getFile(id, u"Player"_s) + Save::extension);
	save->inventory = Load::readWorldFile(folder + getFile(id, u"Inventory"_s) + Save::extension);
	if (save->player == nullptr || save->player->isEmpty()) return nullptr; // Empty if it was dead
	if (save->inventory == nullptr) throw new IOException(u"The inventory of a guest is missing"_s);
	return save;
}

void Host::keep(String id, GuestSave* save) { saves->put(id, save); }

void Host::save(const std::function<void(String filename, List<String>* values)>& write) {
	if (saves == nullptr) return;
	for (Guest* guest : *getGuests()) {
		if (guest->isJoined()) keep(guest->id, guest->save());
	}
	for (MapEntry<String, GuestSave*>* entry : *saves->entrySet()) {
		GuestSave* save = entry->getValue();
		write(getFile(entry->getKey(), u"Player"_s), save->player == nullptr ? new ArrayList<String>() : save->player);
		write(getFile(entry->getKey(), u"Inventory"_s), save->player == nullptr ? new ArrayList<String>() : save->inventory);
	}
}

} // namespace minicraft
