#pragma once

#include "runtime/Runtime.h"

namespace platform {

using namespace runtime;

/** Runs a task once after a delay. The tasks run inside of the main loop. */
class Timer : public Object {
	int delay;
	Runnable* task;
	int64_t deadline = 0;

public:
	Timer(int delay, Runnable* task) : delay(delay), task(task) {}
	void start();
	/** Runs the tasks whose delay has passed. */
	static void pollAll();
};

} // namespace platform
