#include "minicraft/gfx/Ellipsis.h"

#include "minicraft/core/Updater.h"

namespace minicraft {

Ellipsis::Ellipsis(Ellipsis::DotUpdater* updateMethod, int intervalCount) {
	this->updateMethod = updateMethod;
	updateMethod->setIntervalCount(intervalCount);
}

String Ellipsis::updateAndGet() {
	updateMethod->update();
	return get();
}

void Ellipsis::nextInterval(int interval) {}

int Ellipsis::getInterval() {
	return updateMethod->getInterval();
}

int Ellipsis::getIntervalCount() {
	return updateMethod->getIntervalCount();
}

Ellipsis::SequentialEllipsis::SequentialEllipsis()
	: SequentialEllipsis(new Ellipsis::DotUpdater::CallUpdater(Updater::normSpeed * 2 / 3)) {}

Ellipsis::SequentialEllipsis::SequentialEllipsis(Ellipsis::DotUpdater* updater) : Ellipsis(updater, 3) {}

String Ellipsis::SequentialEllipsis::get() {
	StringBuilder* dots = new StringBuilder();
	int ePos = getInterval();
	for (int i = 0; i < getIntervalCount(); i++) {
		if (ePos == i) {
			dots->append(u"."_s);
		} else {
			dots->append(u" "_s);
		}
	}

	return dots->toString();
}

Ellipsis::SmoothEllipsis::SmoothEllipsis() : SmoothEllipsis(new Ellipsis::DotUpdater::TimeUpdater()) {}

Ellipsis::SmoothEllipsis::SmoothEllipsis(Ellipsis::DotUpdater* updater) : Ellipsis(updater, dotString.length() * 2) {
	dots = dotString.toCharArray();
	updater->setEllipsis(this);
}

String Ellipsis::SmoothEllipsis::get() {
	return String(dots);
}

void Ellipsis::SmoothEllipsis::nextInterval(int interval) {
	int epos = modulo(interval, dots.length);
	char16_t set = interval < getIntervalCount() / 2 ? u'.' : u' ';
	dots[epos] = set;
}

Ellipsis::DotUpdater::DotUpdater(int countPerCycle) {
	this->countPerCycle = countPerCycle;
}

void Ellipsis::DotUpdater::setEllipsis(Ellipsis* ellipsis) {
	this->ellipsis = ellipsis;
}

void Ellipsis::DotUpdater::setIntervalCount(int numIntervals) {
	intervalCount = numIntervals;
	countPerInterval = Math::max(1, Math::round(countPerCycle / (float)intervalCount));
}

int Ellipsis::DotUpdater::getInterval() {
	return curInterval;
}

int Ellipsis::DotUpdater::getIntervalCount() {
	return intervalCount;
}

void Ellipsis::DotUpdater::incInterval(int amt) {
	if (ellipsis != nullptr) {
		for (int i = curInterval + 1; i <= curInterval + amt; i++) {
			ellipsis->nextInterval(modulo(i, intervalCount));
		}
	}

	curInterval += amt;
	curInterval %= intervalCount;
}

void Ellipsis::DotUpdater::incCounter(int amt) {
	counter += amt;
	int intervals = divide(counter, countPerInterval);
	if (intervals > 0) {
		incInterval(intervals);
		counter -= intervals * countPerInterval;
	}
}

void Ellipsis::DotUpdater::start() {
	started = true;
}

void Ellipsis::DotUpdater::update() {
	if (!started) {
		start();
	}
}

Ellipsis::DotUpdater::TickUpdater::TickUpdater() : TickUpdater(Updater::normSpeed) {}

Ellipsis::DotUpdater::TickUpdater::TickUpdater(int ticksPerCycle) : Ellipsis::DotUpdater(ticksPerCycle) {}

void Ellipsis::DotUpdater::TickUpdater::start() {
	Ellipsis::DotUpdater::start();
	lastTick = Updater::tickCount;
}

void Ellipsis::DotUpdater::TickUpdater::update() {
	Ellipsis::DotUpdater::update();
	int newTick = Updater::tickCount;
	int ticksPassed = newTick - lastTick;
	lastTick = newTick;
	incCounter(ticksPassed);
}

Ellipsis::DotUpdater::TimeUpdater::TimeUpdater() : TimeUpdater(750) {}

Ellipsis::DotUpdater::TimeUpdater::TimeUpdater(int millisPerCycle) : Ellipsis::DotUpdater(millisPerCycle) {}

void Ellipsis::DotUpdater::TimeUpdater::start() {
	Ellipsis::DotUpdater::start();
	lastTime = System::nanoTime();
}

void Ellipsis::DotUpdater::TimeUpdater::update() {
	Ellipsis::DotUpdater::update();
	int64_t now = System::nanoTime();
	int diffMillis = toInt((now - lastTime) / 1E6);
	lastTime = now;
	incCounter(diffMillis);
}

Ellipsis::DotUpdater::CallUpdater::CallUpdater(int callsPerCycle) : Ellipsis::DotUpdater(callsPerCycle) {}

void Ellipsis::DotUpdater::CallUpdater::update() {
	Ellipsis::DotUpdater::update();
	incCounter(1);
}

} // namespace minicraft
