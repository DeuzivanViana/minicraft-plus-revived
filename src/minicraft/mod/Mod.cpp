#include "minicraft/mod/Mod.h"

#include "minicraft/mod/ContentMods.h"
#include "minicraft/util/Logging.h"
#include "platform/Resources.h"
#include "runtime/Json.h"

#include <vector>

namespace minicraft {

static constexpr int MAX_FILE_SIZE = 1 << 16;

/** Static objects register mods before `main` runs, so the list is created on its first use. */
static std::vector<ModLoader::Factory>& factories() {
	static std::vector<ModLoader::Factory> list;
	return list;
}

static ArrayList<Mod*>* mods = nullptr;

void ModLoader::add(Factory factory) {
	factories().push_back(factory);
}

/** The ids of the mods that are on. */
static File* getEnabledFile() {
	return new File(ContentMods::getFolder(), u"built-in.json"_s);
}

static HashSet<String>* readEnabled() {
	auto* enabled = new HashSet<String>();
	if (!getEnabledFile()->exists()) {
		return enabled;
	}
	try {
		auto* list = new JSONArray(platform::ByteStream::open(getEnabledFile()->toPath(), MAX_FILE_SIZE)->readString());
		for (int i = 0; i < list->length(); i++) {
			enabled->add(list->getString(i));
		}
	} catch (Exception* e) {
		Logging::GAMEHANDLER->warn(u"The list of mods that are on is damaged: {}"_s, Array<Object*> {box(e->getMessage())});
	}
	return enabled;
}

ArrayList<Mod*>* ModLoader::getAll() {
	if (mods == nullptr) {
		mods = new ArrayList<Mod*>();
		for (Factory factory : factories()) {
			mods->add(factory());
		}
	}
	return mods;
}

void ModLoader::startAll() {
	HashSet<String>* enabled = readEnabled();
	for (Mod* mod : *getAll()) {
		if (!mod->enabled && enabled->contains(mod->getId())) {
			mod->enabled = true;
			mod->start();
			Logging::GAMEHANDLER->info(u"Mod started: {}"_s, Array<Object*> {box(mod->getId())});
		}
	}
}

void ModLoader::setEnabled(Mod* mod, bool enabled) {
	if (mod->enabled == enabled) {
		return;
	}
	mod->enabled = enabled;
	if (enabled) {
		mod->start();
	} else {
		mod->stop();
	}
	HashSet<String>* saved = readEnabled(); // Keeps mods that this version of the game was built without
	if (enabled) {
		saved->add(mod->getId());
	} else {
		saved->removeElement(mod->getId());
	}
	auto* list = new JSONArray();
	for (String id : *saved) {
		list->put(box(id));
	}
	ContentMods::getFolder()->mkdirs();
	Files::replace(getEnabledFile()->getPath(), list->toString());
}

bool ModLoader::beforeTick() {
	bool allowed = true;
	for (Mod* mod : *getAll()) {
		allowed &= !mod->enabled || mod->beforeTick();
	}
	return allowed;
}

void ModLoader::afterTick() {
	for (Mod* mod : *getAll()) {
		if (mod->enabled) {
			mod->afterTick();
		}
	}
}

} // namespace minicraft
