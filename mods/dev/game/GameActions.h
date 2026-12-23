#pragma once

#include "dev/Runtime.h"

namespace dev {

/** Runs the changes that the menu asks for between two ticks of the game, when nothing else is using the world. */
class GameActions {
public:
	/** Returns whether a world is being played. Changes are ignored while there is none. */
	static bool isWorldOpen();

	template <class F> static void run(F action) { add(lambda<Runnable>(action)); }
	static void runPending();

	/** The error of the last change that failed, or an empty text. */
	static const std::string& getLastError();

private:
	static void add(Runnable* action);
};

} // namespace dev
