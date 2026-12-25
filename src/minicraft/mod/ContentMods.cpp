#include "minicraft/mod/ContentMods.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ModLand.h"
#include "minicraft/mod/ModOption.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/mod/ui/ModUi.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/util/Logging.h"
#include "platform/Resources.h"
#include "runtime/Json.h"

namespace minicraft {

static ArrayList<ContentMod*>* mods = nullptr;
static bool changed = false; // An archive was added or deleted.

File* ContentMods::getFolder() {
	return new File(Game::gameDir, u"mods"_s);
}

/** The ids of the mods that are off. A new mod is on. */
static File* getDisabledFile() {
	return new File(ContentMods::getFolder(), u"disabled.json"_s);
}

static HashSet<String>* readDisabled() {
	auto* disabled = new HashSet<String>();
	if (!getDisabledFile()->exists()) {
		return disabled;
	}
	try {
		auto* list = new JSONArray(platform::ByteStream::open(getDisabledFile()->toPath(), ContentMod::MAX_JSON_SIZE)->readString());
		for (int i = 0; i < list->length(); i++) {
			disabled->add(list->getString(i));
		}
	} catch (Exception* e) {
		Logging::GAMEHANDLER->warn(u"The list of disabled mods is damaged: {}"_s, Array<Object*> {box(e->getMessage())});
	}
	return disabled;
}

/** Loads a mod after those that it needs. `waiting` has the ids of the mods that wait for this one. */
static void load(ContentMod* mod, HashSet<String>* waiting) {
	if (!mod->enabled || mod->isLoaded() || !mod->error.isEmpty()) {
		return;
	}
	waiting->add(mod->id);
	for (ContentMod::Need* need : *mod->needs) {
		String shown = need->version.isEmpty() ? need->id : need->id + u" "_s + need->version;
		if (waiting->contains(need->id)) {
			mod->error = u"This mod and "_s + need->id + u" need each other"_s;
			return;
		}
		for (ContentMod* other : *mods) {
			if (other->id.equals(need->id)) {
				load(other, waiting);
				if (other->isLoaded()) {
					need->mod = other;
				}
			}
		}
		if (need->mod == nullptr || !need->mod->isAtLeast(need->version)) {
			mod->error = u"This mod needs "_s + shown + (need->mod != nullptr ? u" or newer"_s : u", which is not installed, off or has an error"_s);
			return;
		}
	}
	waiting->removeElement(mod->id);
	ModOption::load(mod);
	mod->load();
}

/** Whether another mod has something to do with the content of this one. */
static bool isConnected(ContentMod* mod) {
	for (ContentMod* other : *mods) {
		for (ContentMod::Need* need : *other->needs) {
			if (other == mod || need->id.equals(mod->id)) {
				return true;
			}
		}
	}
	return false;
}

void ContentMods::loadAll() {
	mods = new ArrayList<ContentMod*>();
	changed = false;
	getFolder()->mkdirs();
	Array<File*> files = getFolder()->listFiles(lambda<FilenameFilter>([](File* folder, String name) -> bool {
		File* file = new File(folder, name);
		return file->isDirectory() ? (new File(file, u"mod.json"_s))->exists() : name.toLowerCase().endsWith(u".zip"_s);
	}));
	if (files == nullptr) {
		return;
	}
	auto* sorted = new TreeMap<String, File*>(lambda<Comparator<String>>([](String a, String b) -> int { return a.compareTo(b); })); // The same order on every computer
	for (File* file : files) {
		sorted->put(file->getName(), file);
	}
	HashSet<String>* disabled = readDisabled();
	auto* ids = new HashSet<String>();
	for (File* file : *sorted->values()) {
		if (mods->size() >= MAX_MODS) {
			Logging::GAMEHANDLER->warn(u"Only the first {} mods are loaded"_s, Array<Object*> {box(MAX_MODS)});
			break;
		}
		ContentMod* mod = new ContentMod(file);
		mods->add(mod);
		mod->enabled = mod->wasEnabled = !disabled->contains(mod->id);
		if (!mod->error.isEmpty()) {
			continue;
		}
		if (!ids->add(mod->id)) {
			mod->error = u"Another mod has the same id: "_s + mod->id;
		}
	}
	for (ContentMod* mod : *mods) {
		load(mod, new HashSet<String>());
	}
	ModInterface::updateKeys();
}

/** Puts a mod without content for worlds in the place of its older self. */
static void replace(int index, ContentMod* next) {
	ContentMod* mod = mods->get(index);
	if (mod->isLoaded()) {
		mod->unload();
	}
	next->enabled = next->wasEnabled = mod->enabled;
	for (ContentMod* other : *mods) {
		if (other != mod && other->id.equals(next->id) && next->error.isEmpty()) {
			next->error = u"Another mod has the same id: "_s + next->id;
		}
	}
	mods->set(index, next);
	if (next->enabled && next->error.isEmpty() && !next->hasWorldContent()) {
		ModOption::load(next);
		next->load();
	}
}

bool ContentMods::reloadInterface(String id) {
	if (hasChanges()) {
		return false;
	}
	for (int i = 0; i < getAll()->size(); i++) {
		ContentMod* mod = mods->get(i);
		if (!mod->id.equals(id) || mod->hasWorldContent() || isConnected(mod)) {
			continue;
		}
		auto* next = new ContentMod(mod->file);
		if ((next->error.isEmpty() && !next->id.equals(id)) || !next->needs->isEmpty()) {
			return false;
		}
		replace(i, next);
		ModInterface::updateKeys();
		return true;
	}
	return false;
}

bool ContentMods::applyInterfaces() {
	bool possible = hasChanges() && !changed;
	for (ContentMod* mod : *getAll()) {
		possible &= mod->enabled == mod->wasEnabled || (!mod->hasWorldContent() && !isConnected(mod));
	}
	if (!possible) {
		return false;
	}
	for (int i = 0; i < mods->size(); i++) {
		ContentMod* mod = mods->get(i);
		if (mod->enabled != mod->wasEnabled) {
			replace(i, new ContentMod(mod->file)); // Its files can have changed.
		}
	}
	ModInterface::updateKeys();
	return true;
}

void ContentMods::reloadAll() {
	ChunkGenerator::waitUntilIdle(); // Its threads read the list of tiles.
	SaveWriter::waitUntilIdle();     // So does the thread that writes chunks.
	for (ContentMod* mod : *getAll()) {
		mod->removeRecipes();
	}
	ModScripts::discardAll();
	ModCreature::removeSpawns();
	ModLand::removeMods();
	ModEvent::removeMods();
	ModRules::removeMods();
	EntityRegistry::removeMods();
	Items::removeMods();
	Sound::removeMods();
	Tiles::removeMods();
	Localization::removeNames();
	Renderer::spriteLinker->removeMods();
	ModUi::forgetIcons();
	loadAll();
	SpriteAnimation::refreshAnimations();
	Renderer::spriteLinker->updateLinkedSheets();
}

ArrayList<ContentMod*>* ContentMods::getAll() {
	if (mods == nullptr) {
		mods = new ArrayList<ContentMod*>();
	}
	return mods;
}

void ContentMods::applyResources() {
	for (ContentMod* mod : *getAll()) {
		if (mod->isLoaded()) {
			mod->applyResources();
		}
	}
}

void ContentMods::updateLanguage() {
	for (ContentMod* mod : *getAll()) {
		mod->updateLanguage();
	}
}

Array<uint8_t> ContentMods::readSound(String key) {
	for (ContentMod* mod : *getAll()) {
		if (Array<uint8_t> bytes = mod->isLoaded() ? mod->readSound(key) : nullptr; bytes != nullptr) {
			return bytes;
		}
	}
	return nullptr;
}

void ContentMods::setEnabled(ContentMod* mod, bool enabled) {
	if (mod->enabled == enabled) {
		return;
	}
	mod->enabled = enabled;
	HashSet<String>* disabled = readDisabled(); // Keeps mods that are not installed at the moment
	if (enabled) {
		disabled->removeElement(mod->id);
	} else {
		disabled->add(mod->id);
	}
	auto* list = new JSONArray();
	for (String id : *disabled) {
		list->put(box(id));
	}
	Files::replace(getDisabledFile()->getPath(), list->toString());
}

ContentMod* ContentMods::importArchive(Array<uint8_t> archive) {
	if (archive.length > ModSource::MAX_ARCHIVE_SIZE) {
		throw new IOException(u"The file is too large"_s);
	}
	ContentMod* mod = nullptr;
	try {
		mod = new ContentMod(new platform::ByteStream(archive));
	} catch (Exception* e) {
		throw new IOException(e->getMessage());
	}
	mod->file = new File(getFolder(), mod->id + u".zip"_s); // The id has only letters, digits and `-`.
	for (ContentMod* other : *getAll()) {
		if (other->id.equals(mod->id) && !other->file->equals(mod->file)) {
			throw new IOException(u"This mod is already installed in "_s + other->file->getName());
		}
	}
	getFolder()->mkdirs();
	platform::ByteStream::replace(mod->file->toPath(), archive);
	for (int i = 0; i < getAll()->size(); i++) {
		if (getAll()->get(i)->file->equals(mod->file)) {
			mod->enabled = getAll()->get(i)->enabled;
			getAll()->remove(i--);
		}
	}
	getAll()->add(mod);
	changed = true;
	return mod;
}

void ContentMods::remove(ContentMod* mod) {
	if (mod->file->isDirectory() || !mod->file->remove()) {
		throw new IOException(u"The file could not be deleted: "_s + mod->file->getName());
	}
	getAll()->removeElement(mod);
	changed = true;
}

bool ContentMods::hasChanges() {
	for (ContentMod* mod : *getAll()) {
		if (mod->enabled != mod->wasEnabled) {
			return true;
		}
	}
	return changed;
}

} // namespace minicraft
