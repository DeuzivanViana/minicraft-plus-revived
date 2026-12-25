#pragma once

#include "runtime/Runtime.h"

#include <cstdint>
#include <iterator>
#include <string_view>

namespace minicraft {

/**
 * Everything that a guest can press, by the names of `InputHandler`. The rest of the keys, such as the ones that pause, save or cheat,
 * and the ones that use the clipboard of the host, cannot be sent at all.
 */
namespace actions {

inline constexpr std::u16string_view NAMES[] = {u"MOVE-UP", u"MOVE-DOWN", u"MOVE-LEFT", u"MOVE-RIGHT", u"CURSOR-UP", u"CURSOR-DOWN", u"CURSOR-LEFT",
	u"CURSOR-RIGHT", u"SELECT", u"EXIT", u"ATTACK", u"MENU", u"CRAFT", u"PICKUP", u"DROP-ONE", u"DROP-STACK", u"SEARCHER-BAR", u"PAGE-UP",
	u"PAGE-DOWN", u"POTIONEFFECTS", u"SIMPPOTIONEFFECTS", u"EXPANDQUESTDISPLAY", u"TOGGLEHUD", u"INFO", u"SHIFT", u"ALT", u"ENTER", u"HOME",
	u"END", u"SHIFT-ENTER", u"SHIFT-SELECT", u"SHIFT+CURSOR-UP", u"SHIFT+CURSOR-DOWN", u"SHIFT+CURSOR-LEFT", u"SHIFT+CURSOR-RIGHT", u"D",
	u"SHIFT-D"};
inline constexpr int COUNT = static_cast<int>(std::size(NAMES));
static_assert(COUNT <= 64);
/** Only these have a name that a player can read, on their keyboard or touch screen. */
inline constexpr int LABELED = 24;

/** The name of one action */
inline String nameOf(int action) { return String(NAMES[action].data(), static_cast<int>(NAMES[action].size())); }
/** The bit of an action, or 0 if guests cannot use it. */
uint64_t bitOf(const String& name);
/** The bits of actions that are separated by a space. */
uint64_t bitsOf(const String& names);
/** The names of the bits, separated by a space, or null if there are none. */
String namesOf(uint64_t bits);

} // namespace actions

} // namespace minicraft
