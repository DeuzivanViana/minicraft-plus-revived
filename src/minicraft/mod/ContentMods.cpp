#include "minicraft/mod/ContentMods.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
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
		} else if (mod->enabled) {
			mod->load();
		}
	}
	ModInterface::updateKeys();
}

bool ContentMods::applyInterfaces() {
	bool possible = hasChanges() && !changed;
	for (ContentMod* mod : *getAll()) {
		possible &= mod->enabled == mod->wasEnabled || !mod->hasWorldContent();
	}
	if (!possible) {
		return false;
	}
	for (int i = 0; i < mods->size(); i++) {
		ContentMod* mod = mods->get(i);
		if (mod->enabled == mod->wasEnabled) {
			continue;
		}
		if (mod->isLoaded()) {
			mod->unload();
		}
		ContentMod* next = new ContentMod(mod->file); // Its files can have changed.
		next->enabled = next->wasEnabled = mod->enabled;
		for (ContentMod* other : *mods) {
			if (other != mod && other->id.equals(next->id) && next->error.isEmpty()) {
				next->error = u"Another mod has the same id: "_s + next->id;
			}
		}
		mods->set(i, next);
		if (next->enabled && next->error.isEmpty() && !next->hasWorldContent()) {
			next->load();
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
	EntityRegistry::removeMods();
	Items::removeMods();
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

void ContentMods::applyTextures() {
	for (ContentMod* mod : *getAll()) {
		mod->applyTextures();
	}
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
