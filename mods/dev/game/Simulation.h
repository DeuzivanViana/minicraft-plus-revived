#pragma once

#include <array>
#include <cstdint>

namespace dev {

/** Pauses the game, runs it tick by tick and measures its ticks. */
class Simulation {
public:
	static constexpr int HISTORY = 240;

	static bool isPaused() { return paused; }
	static void setPaused(bool newPaused) { paused = newPaused; }
	/** Pauses the game after one more tick. */
	static void step();

	/** Returns whether the tick may run. */
	static bool beforeTick();
	static void afterTick();

	/** The duration of the last ticks in milliseconds. The oldest one is at `getNextTick()`. */
	static const std::array<float, HISTORY>& getTickTimes() { return tickTimes; }
	static int getNextTick() { return nextTick; }

private:
	static inline bool paused = false;
	static inline int steps = 0;
	static inline int64_t tickStart = 0;
	static inline int nextTick = 0;
	static inline std::array<float, HISTORY> tickTimes {};
};

} // namespace dev
