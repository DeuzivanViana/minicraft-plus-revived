#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

/**
 * An optional part of the game, which the player turns on in the screen of the mods. The game knows it only through this class: a mod
 * registers itself with a `ModRegistration`, so adding or removing its source files from the build is all it takes to add or remove it.
 */
class Mod : public Object {
	friend class ModLoader;
	bool enabled = false;

public:
	/** Small letters, digits and `-`. The choice of the player is saved with it. */
	virtual String getId() = 0;
	virtual String getName() = 0;
	virtual String getDescription() { return u""_s; }
	bool isEnabled() { return enabled; }

	/** Called when the game is loaded and the mod is on, and each time it is turned on. The window exists, but may still be hidden. */
	virtual void start() {}
	/** Called when it is turned off. It has to undo everything it changed in how the game runs. */
	virtual void stop() {}

	/** Called when a tick of the game is due, on the thread of the game. Returns false to skip the tick, which holds the game still. */
	virtual bool beforeTick() { return true; }

	/** Called after each tick of the game that was not skipped. */
	virtual void afterTick() {}
};

/** Keeps the mods that were compiled into the game. All of them are off until the player turns them on. */
class ModLoader {
public:
	using Factory = Mod* (*)();

	static void add(Factory factory);
	/** Starts the mods that the player turned on. */
	static void startAll();
	static ArrayList<Mod*>* getAll();
	/** Starts or stops a mod at once, and keeps the choice. Throws an `IOException` if it cannot be kept. */
	static void setEnabled(Mod* mod, bool enabled);
	/** Returns whether the game may do its tick. */
	static bool beforeTick();
	static void afterTick();
};

/** Registers a mod when it is created as a static object. */
class ModRegistration {
public:
	explicit ModRegistration(ModLoader::Factory factory) { ModLoader::add(factory); }
};

} // namespace minicraft
