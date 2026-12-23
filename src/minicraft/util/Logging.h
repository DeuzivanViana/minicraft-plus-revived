#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Logging final : public Object {
public:
	static bool logTime;
	static bool logThread;
	/**
	 * Applied only when debug mode is enabled
	 */
	static bool logTrace;
	static bool logLevel;
	static bool fileLogFull;

	// (These) TaggedLogger would be more preferred (than directly Logger.(?:trace|debug|info|warn|error)).
	static TaggedLogger* UNTAGGED;
	static TaggedLogger* GAMEHANDLER;
	static TaggedLogger* CRASHHANDLER;
	static TaggedLogger* WORLD;
	static TaggedLogger* RESOURCEHANDLER;
	static TaggedLogger* RESOURCEHANDLER_LOCALIZATION;
	static TaggedLogger* RESOURCEHANDLER_SOUND;
	static TaggedLogger* RESOURCEHANDLER_SKIN;
	static TaggedLogger* RESOURCEHANDLER_RESOURCEPACK;
	static TaggedLogger* SAVELOAD;
	static TaggedLogger* ACHIEVEMENT;
	static TaggedLogger* ENTITY;
	static TaggedLogger* INVENTORY;
	static TaggedLogger* ITEMS;
	static TaggedLogger* TILES;
	static TaggedLogger* NETWORK;
	static TaggedLogger* QUEST;
	static TaggedLogger* TUTORIAL;
	static TaggedLogger* SPRITE;
	static TaggedLogger* CONTROLLER;
	static TaggedLogger* PLAYER;

	/**
	 * This is defined dynamically.
	 */
	static TaggedLogger* WORLDNAMED;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft
