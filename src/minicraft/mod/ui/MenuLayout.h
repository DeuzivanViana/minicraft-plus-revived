#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ListEntry;

/**
 * Arranges the entries of menus of the game as a mod describes it in `menus.json`. The entries stay those of the game:
 * one that the mod does not name comes at the end, so nothing is lost when the game gets new ones.
 */
class MenuLayout {
	MenuLayout();

public:
	/** Throws an `IOException` if the format is wrong. */
	static void check(JSONObject* menus);
	/** Returns the entries in the order of the first mod that has one for this menu, or as they are. */
	static List<ListEntry*>* arrange(String menu, List<ListEntry*>* entries);
};

} // namespace minicraft
