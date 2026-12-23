#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

/** Tells the runtime the name of each class, since the save files refer to classes by name. */
void registerClasses();

/** Runs the static initializers of the classes that read the command line. */
void initializeCoreClasses();

/**
 * Runs the static initializers of most classes. Each class initializes the classes it needs first.
 * The game folder must be known at this point.
 */
void initializeClasses();

/** Runs the static initializers of the classes that refer to tiles or items. The tiles must be registered at this point. */
void initializeContentClasses();

} // namespace minicraft
