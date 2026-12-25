#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

/**
 * The names of the content of mods, like `calamity/aerite ore`. The slash tells them from the names of the game itself, which have none.
 * The characters that separate fields in the saves are not allowed.
 */
class ContentName {
public:
	static constexpr int MAX_LENGTH = 100;

	/** Whether this is a valid name of the content of a mod. Upper and lower case are the same. */
	static bool isFromMod(String name);
};

} // namespace minicraft
