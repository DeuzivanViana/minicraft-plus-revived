#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

/**
 * An optional part of the game. The game knows mods only through this class: a mod registers itself with a
 * `ModRegistration`, so adding or removing its source files from the build is all it takes to add or remove the mod.
 */
class Mod : public Object {
public:
	virtual String getName() = 0;

	/** Called once, when the game is loaded and just before its window is shown. */
	virtual void start() {}

	/** Called when a tick of the game is due, on the thread of the game. Returns false to skip the tick, which holds the game still. */
	virtual bool beforeTick() { return true; }

	/** Called after each tick of the game that was not skipped. */
	virtual void afterTick() {}
};

/** Keeps the mods that were compiled into the game. */
class ModLoader {
public:
	using Factory = Mod* (*)();

	static void add(Factory factory);
	static void startAll();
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
