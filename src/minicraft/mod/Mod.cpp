#include "minicraft/mod/Mod.h"

#include "minicraft/util/Logging.h"

#include <vector>

namespace minicraft {

/** Static objects register mods before `main` runs, so the list is created on its first use. */
static std::vector<ModLoader::Factory>& factories() {
	static std::vector<ModLoader::Factory> list;
	return list;
}

static ArrayList<Mod*>* mods = nullptr;

void ModLoader::add(Factory factory) {
	factories().push_back(factory);
}

void ModLoader::startAll() {
	mods = new ArrayList<Mod*>();
	for (Factory factory : factories()) {
		Mod* mod = factory();
		mod->start();
		mods->add(mod);
		Logging::GAMEHANDLER->info(u"Mod started: {}"_s, Array<Object*> {box(mod->getName())});
	}
}

bool ModLoader::beforeTick() {
	bool allowed = true;
	for (Mod* mod : *mods) {
		allowed &= mod->beforeTick();
	}
	return allowed;
}

void ModLoader::afterTick() {
	for (Mod* mod : *mods) {
		mod->afterTick();
	}
}

} // namespace minicraft
