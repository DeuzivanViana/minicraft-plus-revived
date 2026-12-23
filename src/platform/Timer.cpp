#include "platform/Timer.h"

namespace platform {

static ArrayList<Timer*>* running() {
	static ArrayList<Timer*>* timers = new ArrayList<Timer*>();
	return timers;
}

void Timer::start() {
	deadline = System::nanoTime() + delay * INT64_C(1000000);
	if (!running()->contains(this)) running()->add(this);
}

void Timer::pollAll() {
	if (running()->isEmpty()) return;
	int64_t now = System::nanoTime();
	for (Timer* timer : running()->toArray()) {
		if (now < timer->deadline) continue;
		running()->removeElement(timer);
		timer->task->run();
	}
}

} // namespace platform
