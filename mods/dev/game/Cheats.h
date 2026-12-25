#pragma once

namespace dev {

/** The cheats that stay on. They are applied again on each tick. */
struct Cheats {
	static inline bool godMode = false;
	static inline bool endlessStamina = false;
	static inline bool noHunger = false;
	static inline bool stopTime = false;
	static inline bool noclip = false;

	static void turnOff();
	static void beforeTick();
	static void afterTick();
};

} // namespace dev
