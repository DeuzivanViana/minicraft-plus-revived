#include "dev/game/LogHistory.h"

#include "dev/Runtime.h"

namespace dev {

class LogRecorder : public Object, public LogListener {
public:
	void logged(TaggedLogger::Level level, const String& tag, const String& message) override {
		std::string text = tag.isEmpty() ? message.toUtf8() : "[" + tag.toUtf8() + "] " + message.toUtf8();
		std::lock_guard<std::mutex> lock(LogHistory::mutex);
		LogHistory::entries.push_back({level, std::move(text)});
		if (LogHistory::entries.size() > LogHistory::LIMIT)
			LogHistory::entries.pop_front();
	}
};

void LogHistory::start() {
	Logger::setListener(new LogRecorder());
}

void LogHistory::stop() {
	Logger::setListener(nullptr);
}

void LogHistory::clear() {
	std::lock_guard<std::mutex> lock(mutex);
	entries.clear();
}

} // namespace dev
