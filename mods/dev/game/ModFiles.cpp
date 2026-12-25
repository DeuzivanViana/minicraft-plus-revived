#include "dev/game/ModFiles.h"

#include "dev/Runtime.h"

#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModReload.h"

#include <chrono>
#include <filesystem>

namespace dev {

using namespace minicraft;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

/** Changes with each file that is added, removed or written. */
static size_t readState() {
	size_t state = 0;
	std::error_code error;
	for (fs::recursive_directory_iterator file(ContentMods::getFolder()->getPath().toUtf8(), error), end; !error && file != end; file.increment(error)) {
		if (file->path().extension() == ".json" && file.depth() == 0)
			continue; // The lists of mods that are on or off
		std::error_code ignored;
		const auto time = static_cast<size_t>(fs::last_write_time(file->path(), ignored).time_since_epoch().count());
		state += std::hash<std::string>()(file->path().string()) ^ (time * 31);
	}
	return state;
}

void ModFiles::beforeTick() {
	static size_t loaded = 0, last = 0;
	static bool wasWatching = false;
	static Clock::time_point lastLook {};
	if (watching && Clock::now() - lastLook > std::chrono::milliseconds(500)) {
		lastLook = Clock::now();
		const size_t state = readState();
		if (!wasWatching)
			loaded = last = state;
		if (state != loaded && state == last) { // Nothing was written since the last look.
			loaded = state;
			requested = true;
		}
		last = state;
	}
	wasWatching = watching;
	if (requested && ModReload::canRun()) {
		requested = false;
		failed = ModReload::run() == ModReload::Result::SaveFailed;
	}
}

} // namespace dev
