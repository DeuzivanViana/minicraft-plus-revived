#pragma once

#include <deque>
#include <mutex>
#include <string>

namespace dev {

/** Keeps the last messages of the log. */
class LogHistory {
public:
	struct Entry {
		int level; // One of `TaggedLogger::Level`
		std::string text;
	};

	static void start();
	static void stop();
	static void clear();

	/** Calls a function with the entries, while no other thread can add one. */
	template <class F> static void read(F function) {
		std::lock_guard<std::mutex> lock(mutex);
		function(static_cast<const std::deque<Entry>&>(entries));
	}

private:
	friend class LogRecorder;
	static constexpr std::size_t LIMIT = 2000;
	static inline std::mutex mutex;
	static inline std::deque<Entry> entries;
};

} // namespace dev
