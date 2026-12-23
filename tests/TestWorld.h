#pragma once

#include "runtime/Runtime.h"

#include <functional>

/** A complete running game, without a player at the keyboard. */
namespace test {

/** Creates a new world and leaves the game in it, with no menu open. */
void createWorld(const runtime::String& name);
/** Loads a world that was saved, like the button of the world list. */
void loadWorld(const runtime::String& name);
/** Runs the tick of the game until the condition is true, which has to happen within ten seconds. */
void tickUntil(const std::function<bool()>& condition);
/** The folder of a world of the test. */
runtime::String worldFolder(const runtime::String& name);

} // namespace test
