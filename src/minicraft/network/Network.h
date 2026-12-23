#pragma once

#include "minicraft/core/Game.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class Entity;
class VersionInfo;

class Network : public Game {
	Network();
	static Random* random;
	static VersionInfo* latestVersion;

public:
	static VersionInfo* getLatestVersion();
	static void findLatestVersion(Action* callback);
	static Entity* getEntity(int eid);
	static int generateUniqueEntityId();
	static bool idIsAvailable(int eid);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
