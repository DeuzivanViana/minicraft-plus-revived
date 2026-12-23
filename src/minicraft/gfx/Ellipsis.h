#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Ellipsis : public Object {
public:
	class SequentialEllipsis;
	class SmoothEllipsis;
	class DotUpdater;

private:
	Ellipsis::DotUpdater* updateMethod = nullptr;

public:
	Ellipsis(Ellipsis::DotUpdater* updateMethod, int intervalCount);
	String updateAndGet();

protected:
	virtual String get() = 0;
	virtual void nextInterval(int interval);
	int getInterval();
	int getIntervalCount();

public:
	class DotUpdater : public Object {
	public:
		class TickUpdater;
		class TimeUpdater;
		class CallUpdater;

	private:
		int countPerCycle = 0;
		int intervalCount = 0;
		int curInterval = 0;
		int countPerInterval = 0;
		int counter = 0;
		Ellipsis* ellipsis = nullptr;
		bool started = false;

	public:
		explicit DotUpdater(int countPerCycle);
		void setEllipsis(Ellipsis* ellipsis);

		// Called by Ellipsis classes, passing their value.
		void setIntervalCount(int numIntervals);
		int getInterval();
		int getIntervalCount();

	private:
		void incInterval(int amt);

	protected:
		void incCounter(int amt);

	public:
		virtual void start();
		virtual void update();
	};
};

class Ellipsis::SequentialEllipsis : public Ellipsis {
public:
	SequentialEllipsis();
	explicit SequentialEllipsis(Ellipsis::DotUpdater* updater);
	String get() override;
};

class Ellipsis::SmoothEllipsis : public Ellipsis {
	static constexpr String dotString = u"   "_s;
	Array<char16_t> dots;

public:
	SmoothEllipsis();
	explicit SmoothEllipsis(Ellipsis::DotUpdater* updater);
	String get() override;
	void nextInterval(int interval) override;
};

class Ellipsis::DotUpdater::TickUpdater : public Ellipsis::DotUpdater {
	int lastTick = 0;

public:
	TickUpdater();
	explicit TickUpdater(int ticksPerCycle);
	void start() override;
	void update() override;
};

class Ellipsis::DotUpdater::TimeUpdater : public Ellipsis::DotUpdater {
	int64_t lastTime = 0;

public:
	TimeUpdater();
	explicit TimeUpdater(int millisPerCycle);
	void start() override;
	void update() override;
};

class Ellipsis::DotUpdater::CallUpdater : public Ellipsis::DotUpdater {
public:
	explicit CallUpdater(int callsPerCycle);
	void update() override;
};

} // namespace minicraft
