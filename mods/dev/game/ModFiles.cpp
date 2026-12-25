#include "dev/game/ModFiles.h"

#include "dev/Runtime.h"

#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModReload.h"

#include <chrono>
#include <filesystem>
#include <map>

namespace dev {

using namespace minicraft;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

using States = std::map<std::string, size_t>;

/** For each file or folder of a mod, a number that changes with each file that is added, removed or written. */
static States readStates() {
	const fs::path mods = ContentMods::getFolder()->getPath().toUtf8();
	States states;
	std::error_code error;
	for (fs::recursive_directory_iterator file(ContentMods::getFolder()->getPath().toUtf8(), error), end; !error && file != end; file.increment(error)) {
		if (file->path().extension() == ".json" && file.depth() == 0)
			continue; // The lists of mods that are on or off
		std::error_code ignored;
		const auto time = static_cast<size_t>(fs::last_write_time(file->path(), ignored).time_since_epoch().count());
		states[fs::relative(file->path(), mods, ignored).begin()->string()] += std::hash<std::string>()(file->path().string()) ^ (time * 31);
	}
	return states;
}

void ModFiles::request(const std::string& folder) {
	requestedFolder = requested && requestedFolder != folder ? "" : folder;
	requested = true;
}

/** The only mod that changed, or an empty text if there are several. */
static std::string findChanged(const States& before, const States& after) {
	std::string changed;
	auto compare = [&](const States& states, const States& others) {
		for (const auto& [name, state] : states) {
			auto other = others.find(name);
			if (other != others.end() && other->second == state)
				continue;
			if (!changed.empty() && changed != name)
				return false;
			changed = name;
		}
		return true;
	};
	return compare(before, after) && compare(after, before) ? changed : "";
}

/** Loads a mod again, or all if there is none in this folder. */
static ModReload::Result reloadFolder(const std::string& folder) {
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (!folder.empty() && mod->file->getName().toUtf8() == folder)
			return ModReload::run(mod->id);
	}
	return ModReload::run();
}

void ModFiles::beforeTick() {
	static States loaded, last;
	static bool wasWatching = false;
	static Clock::time_point lastLook {};
	if (watching && Clock::now() - lastLook > std::chrono::milliseconds(500)) {
		lastLook = Clock::now();
		const States state = readStates();
		if (!wasWatching)
			loaded = last = state;
		if (state != loaded && state == last) { // Nothing was written since the last look.
			request(findChanged(loaded, state));
			loaded = state;
		}
		last = state;
	}
	wasWatching = watching;
	if (requested && ModReload::canRun()) {
		requested = false;
		failed = reloadFolder(requestedFolder) == ModReload::Result::SaveFailed;
	}
}

} // namespace dev
