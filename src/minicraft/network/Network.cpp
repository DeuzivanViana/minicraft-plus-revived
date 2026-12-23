#include "minicraft/network/Network.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/VersionInfo.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/level/Level.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

Random* Network::random = nullptr;
VersionInfo* Network::latestVersion = nullptr;

void Network::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();

	random = new Random();
}

Network::Network() {}

VersionInfo* Network::getLatestVersion() {
	return latestVersion;
}

void Network::findLatestVersion(Action* callback) {
	(new Thread(lambda<Runnable>([=]() {
		Logging::NETWORK->debug(box(u"Fetching release list from GitHub..."_s)); // Fetch the latest version from GitHub
		try {
			JSONArray* versions = new JSONArray(platform::Http::get(u"https://api.github.com/repositories/83168941/releases"_s));
			latestVersion = new VersionInfo(versions->getJSONObject(0)); // The releases are sorted from the newest.
		} catch (IOException* e) {
			(void)e;
			e->printStackTrace();
			latestVersion = new VersionInfo(VERSION, u""_s, u""_s);
		} catch (JSONException* e) {
			(void)e;
			e->printStackTrace();
			latestVersion = new VersionInfo(VERSION, u""_s, u""_s);
		}

		callback->act(); // finished.
	})))->start();
}

Entity* Network::getEntity(int eid) {
	for (Level* level : levels) {
		if (level == nullptr) {
			continue;
		}
		for (Entity* e : level->getEntityArray()) {
			if (e->eid == eid) {
				return e;
			}
		}
	}

	return nullptr;
}

int Network::generateUniqueEntityId() {
	int eid = 0;
	int tries = 0; // Just in case it gets out of hand.
	do {
		tries++;
		if (tries == 1000) {
			Logging::NETWORK->info(box(u"Note: Trying 1000th time to find valid entity id...(Will continue)"_s));
		}

		eid = random->nextInt();
	} while (!idIsAvailable(eid));

	return eid;
}

bool Network::idIsAvailable(int eid) {
	if (eid == 0) {
		return false;
	} // This is reserved for the main player... kind of...
	if (eid < 0) {
		return false;
	} // ID's must be positive numbers.

	for (Level* level : levels) {
		if (level == nullptr) {
			continue;
		}
		for (Entity* e : level->getEntityArray()) {
			if (e->eid == eid) {
				return false;
			}
		}
	}

	return true;
}

} // namespace minicraft
