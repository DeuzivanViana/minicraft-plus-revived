#include "minicraft/screen/ResourcePackDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/BookItem.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/util/BookData.h"
#include "minicraft/util/Logging.h"
#include "minicraft/touch/TouchControls.h"
#include "platform/Platform.h"

namespace minicraft {

ArrayList<ResourcePackDisplay::ResourcePack*>* ResourcePackDisplay::resourcePacks = nullptr;
File* ResourcePackDisplay::FOLDER_LOCATION = nullptr;
ResourcePackDisplay::ResourcePack* ResourcePackDisplay::defaultPack = nullptr;
MinicraftImage* ResourcePackDisplay::defaultLogo = nullptr;

void ResourcePackDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();
	Logging::initClass();
	CrashHandler::ErrorInfo::ErrorType::initClass();

	resourcePacks = new ArrayList<ResourcePackDisplay::ResourcePack*>();
	FOLDER_LOCATION = new File(Game::gameDir + u"/resourcepacks"_s);

	{
		// Initializing the default pack and logo.
		Path* defaultPackPath = platform::Resources::root();

		// Default resources
		try {
			defaultPack = Objects::requireNonNull(
				loadPackFromStream(defaultPackPath, platform::ByteStream::open(defaultPackPath->resolve(u"pack.json"_s)), u"Default"_s));
			defaultPack->enable();
			defaultPack->lock();
			resourcePacks->add(defaultPack);
			defaultLogo = MinicraftImage::createDefaultCompatible(
				platform::ImageFile::read(Objects::requireNonNull(platform::Resources::open(u"/resources/default_pack.png"_s))));
		} catch (IOException* e) {
			(void)e;
			CrashHandler::crashHandle(e);
			throw new RuntimeException(e);
		} catch (MinicraftImage::MinicraftImageDimensionIncompatibleException* e) {
			(void)e;
			CrashHandler::crashHandle(e);

			throw new RuntimeException(e);
		} catch (NullPointerException* e) {
			(void)e;
			CrashHandler::crashHandle(e);

			throw new RuntimeException(e);
		}
	}
}

ResourcePackDisplay::ResourcePackDisplay() : Display(true, true) {
	entries = new ArrayList<ListEntry*>();
	toggleIndicators = new ArrayList<ListEntry*>();
	initPacks();

	indicatorsBuilder =
		(new Menu::Builder(false, 2, RelPos::LEFT, Array<ListEntry*>()))->setPositioning(new Point(20, 60), RelPos::BOTTOM_RIGHT);
	builder = (new Menu::Builder(false, 2, RelPos::LEFT, Array<ListEntry*>()))->setPositioning(new Point(20, 60), RelPos::BOTTOM_LEFT);

	reloadEntries();

	menus = Array<Menu*> {indicatorsBuilder->setEntries(toggleIndicators)->createMenu(), builder->setEntries(entries)->createMenu()};

	selection = 1;

	if (menus[1]->getBounds()->getLeft() - menus[0]->getBounds()->getRight() < padding) {
		menus[1]->translate(menus[0]->getBounds()->getRight() - menus[1]->getBounds()->getLeft() + padding, 0);
	}

	fileWatcher = new ResourcePackDisplay::WatcherThread(this);
}

void ResourcePackDisplay::onSelectionChange(int oldSel, int newSel) {
	Display::onSelectionChange(oldSel, newSel);
	if (oldSel == newSel) {
		return;
	} // this also serves as a protection against access to menus[0] when such may not exist.
	if (menus[1]->getBounds()->getLeft() - menus[0]->getBounds()->getRight() < padding) {
		menus[1]->translate(menus[0]->getBounds()->getRight() - menus[1]->getBounds()->getLeft() + padding, 0);
	}
}

void ResourcePackDisplay::reloadEntries() {
	// Entries will hold selectable resource pack entries,
	// toggleIndicators just indicate whether a pack is enabled
	entries->clear();
	toggleIndicators->clear();
	for (ResourcePackDisplay::ResourcePack* pack : *resourcePacks) { // List all available resource packs
		entries->add(new SelectEntry(pack->name, lambda<Action>([=, this]() {
			pack->toggle();
			changed = true;
		}),
			false));
		toggleIndicators->add(new CustomSelectEntry(this, pack, u"✓"_s, lambda<Action>([=, this]() {}), false));
		toggleIndicators->get(toggleIndicators->size() - 1)->setSelectable(false);
	}
	entries->get(toggleIndicators->size() - 1)->setSelectable(false);
}

void ResourcePackDisplay::refreshEntries() {
	reloadEntries();
	Array<Menu*> newMenus =
		Array<Menu*> {indicatorsBuilder->setEntries(toggleIndicators)->createMenu(), builder->setEntries(entries)->createMenu()};

	// Reapplying selections.
	newMenus[0]->setSelection(menus[0]->getSelection());
	newMenus[1]->setSelection(menus[1]->getSelection());

	menus = newMenus;

	// Translate position.
	onSelectionChange(selection ^ 1, selection);
}

void ResourcePackDisplay::onExit() {
	releaseUnloadedPacks();
	fileWatcher->close(); // Removes watcher.
	new Save();
	if (changed) {
		reloadResources();
	}
}

Array<TouchAction*> ResourcePackDisplay::getTouchActions() {
	return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.info"_s, u"MENU"_s)};
}

void ResourcePackDisplay::tick(InputHandler* input) {
	// Overrides the default tick handler.
	if (input->getMappedKey(u"cursor-right"_s)->isClicked()) {      // Move the selected pack down.
		if (menus[1]->getSelection() < resourcePacks->size() - 2) { // Only if it has space to move down (and stay above default)
			int i = menus[1]->getSelection();
			ResourcePackDisplay::ResourcePack* swap = resourcePacks->get(i + 1);
			resourcePacks->set(i + 1, resourcePacks->get(i));
			resourcePacks->set(i, swap);
			menus[1]->setSelection(i + 1);
			changed = true;
			refreshEntries();
			Sound::play(u"select"_s);
		}

		return;
	} else if (input->getMappedKey(u"cursor-left"_s)->isClicked()) { // Move the selected pack up.
		if (menus[1]->getSelection() > 0 && resourcePacks->get(menus[1]->getSelection()) != defaultPack) {
			int i = menus[1]->getSelection();
			ResourcePackDisplay::ResourcePack* swap = resourcePacks->get(i - 1);
			resourcePacks->set(i - 1, resourcePacks->get(i));
			resourcePacks->set(i, swap);
			menus[1]->setSelection(i - 1);
			changed = true;
			refreshEntries();
			Sound::play(u"select"_s);
		}

		return;
	} else if (input->getMappedKey(u"menu"_s)->isClicked()) {
		ResourcePackDisplay::ResourcePack* pack = resourcePacks->get(menus[1]->getSelection());
		Game::setDisplay(new PopupDisplay((PopupDisplay::PopupConfig*)nullptr, Array<String> {pack->name, pack->description}));
	}

	Display::tick(input);
}

void ResourcePackDisplay::render(Screen* screen) {
	Display::render(screen);

	// Title
	Font::drawCentered(
		Localization::getLocalized(u"minicraft.displays.resource_packs.display.title"_s, Array<Object*>()), screen, 6, Color::WHITE);

	// Info text at the bottom.
	if (Game::input->anyControllerConnected()) {
		Font::drawCentered(
			Localization::getLocalized(u"minicraft.displays.resource_packs.display.help.keyboard_needed"_s, Array<Object*>()), screen,
			Screen::h - 41, Color::DARK_GRAY);
	}
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.resource_packs.display.help.move"_s,
						   Array<Object*> {box(Game::input->getMapping(u"cursor-up"_s)), box(Game::input->getMapping(u"cursor-down"_s))}),
		screen, Screen::h - 33, Color::DARK_GRAY);
	Font::drawCentered(
		Localization::getLocalized(u"minicraft.displays.resource_packs.display.help.reorder"_s,
			Array<Object*> {box(Game::input->getMapping(u"cursor-left"_s)), box(Game::input->getMapping(u"cursor-right"_s))}),
		screen, Screen::h - 25, Color::DARK_GRAY);
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.resource_packs.display.help.select"_s,
						   Array<Object*> {box(Game::input->getMapping(u"select"_s))}),
		screen, Screen::h - 17, Color::DARK_GRAY);
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.resource_packs.display.help.info"_s,
						   Array<Object*> {box(Game::input->getMapping(u"menu"_s))}),
		screen, Screen::h - 9, Color::DARK_GRAY);

	if (resourcePacks->size() > 0) { // If there is any pack that can be selected.
		MinicraftImage* logo = resourcePacks->get(menus[1]->getSelection())->logo;
		int h = logo->height / 8;
		int w = logo->width / 8;
		int xo = (Screen::w - logo->width) / 2;
		int yo = 36 - logo->height / 2;

		for (int y = 0; y < h; y++) {
			for (int x = 0; x < w; x++) {
				// Resource pack logo
				screen->render(xo + x * 8, yo + y * 8, x, y, 0, logo);
			}
		}
	}
}

String ResourcePackDisplay::readStringFromInputStream(platform::ByteStream* in) {
	return in->readString();
}

ResourcePackDisplay::ResourcePack* ResourcePackDisplay::loadPackFromStream(Path* url, platform::ByteStream* packMeta, String filename) {
	JSONObject* meta = new JSONObject(readStringFromInputStream(packMeta));
	return new ResourcePackDisplay::ResourcePack(
		url, meta->getInt(u"pack_format"_s), meta->optString(u"name"_s, filename), meta->optString(u"description"_s, u"No description"_s));
}

ResourcePackDisplay::ResourcePack* ResourcePackDisplay::loadPackMetadata(Path* fileUrl) {
	try {
		File* file = fileUrl->toFile();
		if (file->isDirectory()) {
			return loadPackFromStream(fileUrl, platform::ByteStream::open(fileUrl->resolve(u"pack.json"_s)), file->getName());
		} else {
			platform::ZipFile* zip = new platform::ZipFile(file);
			platform::ZipEntry* entry = zip->getEntry(u"pack.json"_s);
			if (entry != nullptr) {
				ResourcePackDisplay::ResourcePack* pack = loadPackFromStream(fileUrl, zip->getInputStream(entry), file->getName());
				zip->close();
				return pack;
			}

			zip->close();
			// pack.json is missing.
			CrashHandler::errorHandle(new IOException(u"pack.json not found"_s),
				new CrashHandler::ErrorInfo(u"Resource Pack not Supported"_s, CrashHandler::ErrorInfo::ErrorType::HANDLED,
					String::format(u"Missing pack.json in resource pack: %s."_s, Array<Object*> {fileUrl})));
		}
	} catch (JSONException* e) {
		(void)e;
		CrashHandler::errorHandle(e, new CrashHandler::ErrorInfo(u"Cannot Load Resource Pack"_s, CrashHandler::ErrorInfo::ErrorType::REPORT,
										 String::format(u"Unable to load resource pack: %s."_s, Array<Object*> {fileUrl})));
	} catch (IOException* e) {
		(void)e;
		CrashHandler::errorHandle(e, new CrashHandler::ErrorInfo(u"Cannot Load Resource Pack"_s, CrashHandler::ErrorInfo::ErrorType::REPORT,
										 String::format(u"Unable to load resource pack: %s."_s, Array<Object*> {fileUrl})));
	}

	return nullptr;
}

void ResourcePackDisplay::initPacks() {
	// Generate resource packs folder
	if (FOLDER_LOCATION->mkdirs()) {
		Logging::RESOURCEHANDLER_RESOURCEPACK->info(u"Created resource packs folder at {}."_s, Array<Object*> {FOLDER_LOCATION});
	}

	ArrayList<Path*>* urls = new ArrayList<Path*>();
	urls->add(defaultPack->packRoot); // Add default pack first

	// Add already recognized resourcePacks
	for (ResourcePackDisplay::ResourcePack* pack : *resourcePacks) {
		if (!urls->contains(pack->packRoot)) {
			urls->add(pack->packRoot);
		}
	}

	// Read and add the folder (that contains a pack.json) or .zip file to the resource pack list.
	// Only accept files ending with .zip or directory.
	for (File* file : Objects::requireNonNull(FOLDER_LOCATION->listFiles(lambda<FilenameFilter>([=](File* dur, String name) -> bool {
			 if (name.endsWith(u".zip"_s)) {
				 return true;
			 }
			 Path* path = dur->toPath()->resolve(name);
			 return Files::isDirectory(path) && Files::exists(path->resolve(u"pack.json"_s));
		 })))) {
		Path* url = file->toPath();
		if (!urls->contains(url)) {
			urls->add(url);
		}
	}

	refreshResourcePacks(urls);
}

ResourcePackDisplay::ResourcePack* ResourcePackDisplay::findPackByURL(Path* url) {
	for (ResourcePackDisplay::ResourcePack* pack : *resourcePacks) {
		if (pack->packRoot->equals(url)) {
			return pack;
		}
	}

	return nullptr;
}

void ResourcePackDisplay::refreshResourcePacks(List<Path*>* urls) {
	// Reverse from entry-order (default last) to priority order (default first)
	Collections::reverse(resourcePacks);

	Logging::RESOURCEHANDLER_RESOURCEPACK->debug(box(u"Refreshing from "_s + urls));
	for (Path* url : *urls) {
		ResourcePackDisplay::ResourcePack* pack = findPackByURL(url);
		if (pack != nullptr) { // Re-check and refresh if it exists
			if (pack == defaultPack || url->toFile()->exists()) {
				pack->refreshPack();
			} else {
				// Remove if it doesn't exist
				resourcePacks->removeElement(pack);
			}
		} else { // Add as a new pack
			pack = loadPackMetadata(url);
			if (pack != nullptr) {
				resourcePacks->add(pack);
			}
		}
	}

	// Reverse from priority-order (default first) to entry order (default last)
	Collections::reverse(resourcePacks);
}

void ResourcePackDisplay::releaseUnloadedPacks() {
	for (int i = 0; i < resourcePacks->size(); i++) {
		if (!resourcePacks->get(i)->isEnabled()) {
			resourcePacks->remove(i--); // Releases unloaded packs.
		}
	}
}

void ResourcePackDisplay::loadResourcePacks(Array<String> names) {
	for (String name : names) {
		for (ResourcePackDisplay::ResourcePack* pack : *resourcePacks) {
			if (pack->packRoot->equals(FOLDER_LOCATION->toPath()->resolve(name))) {
				pack->enable();
			}
		}
	}
}

ArrayList<String>* ResourcePackDisplay::getLoadedPacks() {
	ArrayList<String>* packs = new ArrayList<String>();
	for (ResourcePackDisplay::ResourcePack* pack : *resourcePacks) {
		if (pack != defaultPack && pack->isEnabled()) {
			packs->add(pack->packRoot->toFile()->getName());
		}
	}

	return packs;
}

void ResourcePackDisplay::reloadResources() {
	ArrayList<ResourcePackDisplay::ResourcePack*>* loadQuery = new ArrayList<ResourcePackDisplay::ResourcePack*>();
	loadQuery->addAll(resourcePacks);
	Collections::reverse(loadQuery);

	// Clear all previously loaded resources.
	Renderer::spriteLinker->resetSprites();
	Localization::resetLocalizations();
	BookData::resetBooks();
	Sound::resetSounds();
	SpriteAnimation::resetMetadata();
	for (ResourcePackDisplay::ResourcePack* pack : *loadQuery) {
		if (pack->openStream()) {
			try {
				loadTextures(pack);
				loadLocalization(pack);
				loadBooks(pack);
				loadSounds(pack);
				pack->close();
			} catch (IOException* e) {
				(void)e;
				CrashHandler::errorHandle(e);
			}
		}
	}

	ContentMods::applyResources();
	SpriteAnimation::refreshAnimations();
	Renderer::spriteLinker->updateLinkedSheets();
	Localization::loadLanguage();

	// Refreshing skins
	SkinDisplay::refreshSkins();
	SkinDisplay::releaseSkins();
}

void ResourcePackDisplay::loadTextures(ResourcePackDisplay::ResourcePack* pack) {
	for (String t : *pack->getFiles(u"assets/textures/"_s, nullptr)) {
		switch (indexOfString(
			t, {u"assets/textures/entity/"_s, u"assets/textures/gui/"_s, u"assets/textures/item/"_s, u"assets/textures/tile/"_s})) {
			case 0: // "assets/textures/entity/"
				loadTextures(pack, SpriteLinker::SpriteType::Entity);
				break;
			case 1: // "assets/textures/gui/"
				loadTextures(pack, SpriteLinker::SpriteType::Gui);
				break;
			case 2: // "assets/textures/item/"
				loadTextures(pack, SpriteLinker::SpriteType::Item);
				break;
			case 3: // "assets/textures/tile/"
				loadTextures(pack, SpriteLinker::SpriteType::Tile);
				break;
		}
	}
}

void ResourcePackDisplay::loadTextures(ResourcePackDisplay::ResourcePack* pack, SpriteLinker::SpriteType* type) {
	String path = u"assets/textures/"_s;
	switch (type->ordinal()) {
		case SpriteLinker::SpriteType::ORD_Entity:
			path += u"entity/"_s;
			break;
		case SpriteLinker::SpriteType::ORD_Gui:
			path += u"gui/"_s;
			break;
		case SpriteLinker::SpriteType::ORD_Item:
			path += u"item/"_s;
			break;
		case SpriteLinker::SpriteType::ORD_Tile:
			path += u"tile/"_s;
			break;
	}

	ArrayList<String>* pngs = pack->getFiles(path, lambda<ResourcePackDisplay::ResourcePack::FilesFilter>([=](Path* p, bool isDir) -> bool {
		return p->toString().endsWith(u".png"_s) && !isDir;
	}));
	if (type == SpriteLinker::SpriteType::Tile) {
		// Loading sprite sheet metadata.
		for (String m : *pack->getFiles(path, lambda<ResourcePackDisplay::ResourcePack::FilesFilter>([=](Path* p, bool isDir) -> bool {
				 return p->toString().endsWith(u".png.json"_s) && !isDir;
			 }))) {
			try {
				JSONObject* obj = new JSONObject(readStringFromInputStream(pack->getResourceAsStream(m)));
				SpriteLinker::SpriteMeta* meta = new SpriteLinker::SpriteMeta();
				String imgName = m.substring(0, m.length() - 5);
				pngs->removeElement(imgName);
				platform::Image* image = platform::ImageFile::read(pack->getResourceAsStream(imgName));

				// Applying animations.
				MinicraftImage* sheet = nullptr;
				JSONObject* animation = obj->optJSONObject(u"animation"_s);
				if (animation != nullptr) {
					meta->frametime = animation->getInt(u"frametime"_s);
					meta->frames = image->getHeight() / 16;
					if (meta->frames == 0) {
						throw new IOException(new IllegalArgumentException(
							String::format(u"Invalid frames 0 detected with {} in pack: {}"_s, Array<Object*> {box(m), box(pack->name)})));
					}
					validateImageAsset(pack, imgName, image, 16, 16 * meta->frames);
					sheet = new MinicraftImage(image, 16, 16 * meta->frames);
				} else {
					validateImageAsset(pack, imgName, image, 16, 16);
					sheet = new MinicraftImage(image, 16, 16);
				}
				Renderer::spriteLinker->setSprite(type, m.substring(path.length(), m.length() - 9), sheet);

				JSONObject* borderObj = obj->optJSONObject(u"border"_s);
				if (borderObj != nullptr) {
					meta->border = borderObj->optString(u"key"_s);
					if (meta->border.isEmpty()) {
						meta->border = nullptr;
					}
					if (meta->border != nullptr) {
						String borderK = path + meta->border + u".png"_s;
						pngs->removeElement(borderK);
						try {
							platform::Image* img = platform::ImageFile::read(pack->getResourceAsStream(borderK));
							validateImageAsset(pack, borderK, img, 24, 24);
							Renderer::spriteLinker->setSprite(type, meta->border, new MinicraftImage(img, 24, 24));
						} catch (IOException* e) {
							(void)e;
							Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
								e, u"Unable to read {} with {} in pack: {}"_s, Array<Object*> {box(borderK), box(m), box(pack->name)});
							meta->border = nullptr;
						}
					}

					meta->corner = borderObj->optString(u"corner"_s);
					if (meta->corner.isEmpty()) {
						meta->corner = nullptr;
					}
					if (meta->corner != nullptr) {
						String cornerK = path + meta->corner + u".png"_s;
						pngs->removeElement(cornerK);
						try {
							platform::Image* img = platform::ImageFile::read(pack->getResourceAsStream(cornerK));
							validateImageAsset(pack, cornerK, img, 16, 16);
							Renderer::spriteLinker->setSprite(type, meta->corner, new MinicraftImage(img, 16, 16));
						} catch (IOException* e) {
							(void)e;
							Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
								e, u"Unable to read {} with {} in pack: {}"_s, Array<Object*> {box(cornerK), box(m), box(pack->name)});
							meta->corner = nullptr;
						}
					}
				}

				SpriteAnimation::setMetadata(m.substring(path.length(), m.length() - 9), meta);
			} catch (JSONException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
					e, u"Unable to read {} in pack: {}"_s, Array<Object*> {box(m), box(pack->name)});
			} catch (IOException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
					e, u"Unable to read {} in pack: {}"_s, Array<Object*> {box(m), box(pack->name)});
			}
		}
	}

	// Loading the left pngs.
	for (String p : *pngs) {
		try {
			platform::Image* image = platform::ImageFile::read(pack->getResourceAsStream(p));
			MinicraftImage* sheet = nullptr;
			if (type == SpriteLinker::SpriteType::Item) {
				validateImageAsset(pack, p, image, 8, 8);
				sheet = new MinicraftImage(image, 8, 8); // Set the minimum tile sprite size.
			} else if (type == SpriteLinker::SpriteType::Tile) {
				validateImageAsset(pack, p, image, 16, 16);
				sheet = new MinicraftImage(image, 16, 16); // Set the minimum item sprite size.
			} else {
				validateImageAsset(pack, p, image);
				sheet = new MinicraftImage(image);
			}

			Renderer::spriteLinker->setSprite(type, p.substring(path.length(), p.length() - 4), sheet);
		} catch (IOException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_RESOURCEPACK->warn(u"Unable to load {} in pack : {}"_s, Array<Object*> {box(p), box(pack->name)});
		}
	}
}

void ResourcePackDisplay::validateImageAsset(ResourcePackDisplay::ResourcePack* pack, String key, platform::Image* image) {
	try {
		MinicraftImage::validateImageDimension(image);
	} catch (MinicraftImage::MinicraftImageDimensionIncompatibleException* e) {
		(void)e;
		Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
			u"Potentially incompatible image detected: {} in pack: {}: image size ({}x{}) is not in multiple of 8."_s,
			Array<Object*> {box(key), box(pack->name), box(e->getWidth()), box(e->getHeight())});
	}
}

void ResourcePackDisplay::validateImageAsset(
	ResourcePackDisplay::ResourcePack* pack, String key, platform::Image* image, int width, int height) {
	validateImageAsset(pack, key, image);
	try {
		MinicraftImage::validateImageDimension(image, width, height);
	} catch (MinicraftImage::MinicraftImageRequestOutOfBoundsException* e) {
		(void)e;
		Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
			u"Potentially incompatible image detected: {} in pack: {}: image size ({}x{}) is smaller than the required ({}x{})."_s,
			Array<Object*> {box(key), box(pack->name), box(e->getSourceWidth()), box(e->getSourceWidth()), box(e->getRequestedWidth()),
				box(e->getRequestedHeight())});
	}
}

void ResourcePackDisplay::loadLocalization(ResourcePackDisplay::ResourcePack* pack) {
	JSONObject* langJSON = nullptr;
	try {
		langJSON = (new JSONObject(readStringFromInputStream(pack->getResourceAsStream(u"pack.json"_s))))->optJSONObject(u"language"_s);
	} catch (JSONException* e1) {
		(void)e1;
		Logging::RESOURCEHANDLER_RESOURCEPACK->debug(e1, u"Unable to load pack.json in pack: {}"_s, Array<Object*> {box(pack->name)});
	} catch (IOException* e1) {
		(void)e1;
		Logging::RESOURCEHANDLER_RESOURCEPACK->debug(e1, u"Unable to load pack.json in pack: {}"_s, Array<Object*> {box(pack->name)});
	}

	if (langJSON != nullptr) {
		for (String loc : *langJSON->keySet()) {
			try {
				Locale* locale = Locale::forLanguageTag(loc);
				JSONObject* info = langJSON->getJSONObject(loc);
				Localization::addLocale(
					locale, new Localization::LocaleInformation(locale, info->getString(u"name"_s), info->getString(u"region"_s)));
			} catch (JSONException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_RESOURCEPACK->debug(
					e, u"Invalid localization configuration in pack: {}"_s, Array<Object*> {box(pack->name)});
			}
		}
	}

	for (String f : *pack->getFiles(u"assets/localization/"_s,
			 lambda<ResourcePackDisplay::ResourcePack::FilesFilter>(
				 [=](Path* path, bool isDir) -> bool { return path->toString().endsWith(u".json"_s) && !isDir; }))) {
		String str = Path::get(f, Array<String>())->getFileName()->toString();
		try { // JSON verification.
			String json = readStringFromInputStream(pack->getResourceAsStream(f));
			JSONObject* obj = new JSONObject(json);
			for (String k : *obj->keySet()) {
				obj->getString(k);
			}

			// Add verified localization.
			Localization::addLocalization(Locale::forLanguageTag(str.substring(0, str.length() - 5)), json);
		} catch (IOException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_LOCALIZATION->debug(
				e, u"Unable to load localization: {} in pack : {}"_s, Array<Object*> {box(f), box(pack->name)});
		} catch (JSONException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_LOCALIZATION->debug(
				e, u"Invalid JSON format detected in localization: {} in pack : {}"_s, Array<Object*> {box(f), box(pack->name)});
		}
	}
}

void ResourcePackDisplay::loadBooks(ResourcePackDisplay::ResourcePack* pack) {
	for (String path : *pack->getFiles(
			 u"assets/books"_s, lambda<ResourcePackDisplay::ResourcePack::FilesFilter>(
									[=](Path* path, bool isDir) -> bool { return path->toString().endsWith(u".txt"_s) && !isDir; }))) {
		try {
			String book = BookData::loadBook(readStringFromInputStream(pack->getResourceAsStream(path)));
			switch (indexOfString(path, {u"assets/books/about.txt"_s, u"assets/books/credits.txt"_s, u"assets/books/instructions.txt"_s,
											u"assets/books/antidous.txt"_s, u"assets/books/game_guide.txt"_s})) {
				case 0: // "assets/books/about.txt"
					BookData::about = lambda<BookItem::BookContent>([=]() -> String { return book; });
					break;
				case 1: // "assets/books/credits.txt"
					BookData::credits = lambda<BookItem::BookContent>([=]() -> String { return book; });
					break;
				case 2: // "assets/books/instructions.txt"
					BookData::instructions = lambda<BookItem::BookContent>([=]() -> String { return book; });
					break;
				case 3: // "assets/books/antidous.txt"
					BookData::antVenomBook = lambda<BookItem::BookContent>([=]() -> String { return book; });
					break;
				case 4: // "assets/books/game_guide.txt"
					BookData::storylineGuide = lambda<BookItem::BookContent>([=]() -> String { return book; });
					break;
			}
		} catch (IOException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_LOCALIZATION->debug(
				e, u"Unable to load book: {} in pack : {}"_s, Array<Object*> {box(path), box(pack->name)});
		}
	}
}

void ResourcePackDisplay::loadSounds(ResourcePackDisplay::ResourcePack* pack) {
	for (String f : *pack->getFiles(
			 u"assets/sound/"_s, lambda<ResourcePackDisplay::ResourcePack::FilesFilter>(
									 [=](Path* path, bool isDir) -> bool { return path->toString().endsWith(u".wav"_s) && !isDir; }))) {
		String name = Path::get(f, Array<String>())->getFileName()->toString();
		try {
			Sound::loadSound(name.substring(0, name.length() - 4), pack->getResourceAsStream(f), pack->name);
		} catch (IOException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_LOCALIZATION->debug(
				e, u"Unable to load audio: {} in pack : {}"_s, Array<Object*> {box(f), box(pack->name)});
		}
	}
}

ResourcePackDisplay::WatcherThread::WatcherThread(ResourcePackDisplay* outer) : Thread(u"Resource Pack File Watcher"_s), outer(outer) {
	try {
		watcher = new platform::DirectoryWatcher(FOLDER_LOCATION->toPath());
	} catch (IOException* e) {
		(void)e;
		CrashHandler::errorHandle(e, new CrashHandler::ErrorInfo(u"Unable to Watch File"_s,
										 CrashHandler::ErrorInfo::ErrorType::UNHANDLEABLE, u"Unable to create file water service."_s));
	}

	start();
	Logging::RESOURCEHANDLER_RESOURCEPACK->debug(box(u"WatcherThread started."_s));
}

void ResourcePackDisplay::WatcherThread::run() {
	while (running) {
		try {
			Thread::sleep((int64_t)500);
			ArrayList<Path*>* urls = new ArrayList<Path*>(watcher->poll());

			if (urls->size() > 0) {
				Logging::RESOURCEHANDLER_RESOURCEPACK->debug(box(u"Refreshing resource packs."_s));
				refreshResourcePacks(urls);
				outer->refreshEntries();
			}
		} catch (InterruptedException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_RESOURCEPACK->trace(box(u"File watcher terminated."_s));
			return;
		}
	}

	Logging::RESOURCEHANDLER_RESOURCEPACK->trace(box(u"File watcher terminated."_s));
}

void ResourcePackDisplay::WatcherThread::close() {
	running = false;
}

ResourcePackDisplay::ResourcePack::ResourcePack(Path* packRoot, int packFormat, String name, String desc) {
	this->packRoot = packRoot;
	this->isZip = packRoot->toString().endsWith(u".zip"_s);
	this->packFormat = packFormat;
	this->name = name;
	this->description = desc;
	refreshPack();
}

void ResourcePackDisplay::ResourcePack::refreshPack() {
	// Refresh pack logo.png.
	try {
		openStream();
		platform::ByteStream* in = getResourceAsStream(u"pack.png"_s);
		if (in != nullptr) {
			logo = MinicraftImage::createDefaultCompatible(platform::ImageFile::read(in));

			// Logo size verification.
			int h = logo->height;
			int w = logo->width;
			if (h == 0 || w == 0 || h % 8 != 0 || w % 8 != 0 || h > 32 || w > Screen::w) {
				throw new IOException(String::format(u"Unacceptable logo size: %s;%s"_s, Array<Object*> {box(w), box(h)}));
			}
		} else {
			Logging::RESOURCEHANDLER_RESOURCEPACK->trace(
				u"Pack logo not found in pack: {}, loading default logo instead."_s, Array<Object*> {box(name)});
			logo = defaultLogo;
		}
		close();
	} catch (IOException* e) {
		(void)e;
		Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
			e, u"Unable to load logo in pack: {}, loading default logo instead."_s, Array<Object*> {box(name)});
		if (this == defaultPack) {
			try {
				logo = new MinicraftImage(
					platform::ImageFile::read(Objects::requireNonNull(platform::Resources::open(u"/resources/logo.png"_s))));
			} catch (IOException* e1) {
				(void)e1;
				CrashHandler::crashHandle(e1);
			} catch (NullPointerException* e1) {
				(void)e1;
				CrashHandler::crashHandle(e1);
			}
		} else {
			logo = defaultLogo;
		}
	} catch (NullPointerException* e) {
		(void)e;
		Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
			e, u"Unable to load logo in pack: {}, loading default logo instead."_s, Array<Object*> {box(name)});
		if (this == defaultPack) {
			try {
				logo = new MinicraftImage(
					platform::ImageFile::read(Objects::requireNonNull(platform::Resources::open(u"/resources/logo.png"_s))));
			} catch (IOException* e1) {
				(void)e1;
				CrashHandler::crashHandle(e1);
			} catch (NullPointerException* e1) {
				(void)e1;
				CrashHandler::crashHandle(e1);
			}
		} else {
			logo = defaultLogo;
		}
	} catch (MinicraftImage::MinicraftImageDimensionIncompatibleException* e) {
		(void)e;
		Logging::RESOURCEHANDLER_RESOURCEPACK->warn(
			e, u"Unable to load logo in pack: {}, loading default logo instead."_s, Array<Object*> {box(name)});
		if (this == defaultPack) {
			try {
				logo = new MinicraftImage(
					platform::ImageFile::read(Objects::requireNonNull(platform::Resources::open(u"/resources/logo.png"_s))));
			} catch (IOException* e1) {
				(void)e1;
				CrashHandler::crashHandle(e1);
			} catch (NullPointerException* e1) {
				(void)e1;
				CrashHandler::crashHandle(e1);
			}
		} else {
			logo = defaultLogo;
		}
	}
}

bool ResourcePackDisplay::ResourcePack::isEnabled() {
	return enabled;
}

void ResourcePackDisplay::ResourcePack::lock() {
	locked = true;
}

void ResourcePackDisplay::ResourcePack::enable() {
	if (locked) {
		return;
	}
	enabled = true;
}

void ResourcePackDisplay::ResourcePack::toggle() {
	if (locked) {
		return;
	}
	enabled = !enabled;
}

bool ResourcePackDisplay::ResourcePack::openStream() {
	try {
		if (!this->isZip) {
			return Files::exists(this->packRoot) && Files::isDirectory(this->packRoot);
		}

		zipFile = new platform::ZipFile(this->packRoot->toFile());
		return opened = true;
	} catch (IOException* e) {
		(void)e;
		e->printStackTrace();
		return opened = false;
	}
}

void ResourcePackDisplay::ResourcePack::close() {
	if (opened) {
		zipFile->close();
		zipFile = nullptr;
		opened = false;
	}
}

platform::ByteStream* ResourcePackDisplay::ResourcePack::getResourceAsStream(String path) {
	if (this->isZip) {
		platform::ZipEntry* entry = zipFile->getEntry(path);
		if (entry == nullptr) {
			throw new IOException(u"Entry not found: "_s + path);
		}
		return zipFile->getInputStream(entry);
	} else {
		return platform::ByteStream::open(this->packRoot->resolve(path));
	}
}

ArrayList<String>* ResourcePackDisplay::ResourcePack::getFiles(String path, ResourcePackDisplay::ResourcePack::FilesFilter* filter) {
	ArrayList<String>* paths = new ArrayList<String>();

	if (this->isZip) {
		for (platform::ZipEntry* entry : *zipFile->entries()) {
			Path* parent = nullptr;
			if ((parent = Path::get(entry->getName(), Array<String>())->getParent()) != nullptr
				&& parent->equals(Path::get(path, Array<String>()))
				&& (filter == nullptr || filter->check(Path::get(entry->getName(), Array<String>()), entry->isDirectory()))) {
				String entryName = entry->getName();
				if (!this->packRoot->resolve(entryName)->normalize()->startsWith(this->packRoot)) {
					continue;
				}
				paths->add(entryName);
			}
		}
	} else if (Files::exists(this->packRoot->resolve(path))) {
		for (File* file : this->packRoot->resolve(path)->toFile()->listFiles()) {
			Path* p = file->toPath();
			bool isDir = file->isDirectory();
			if (filter == nullptr || filter->check(p, isDir)) {
				String pathStr = this->packRoot->relativize(p)->toString().replace(u'\\', u'/');
				if (isDir && !pathStr.endsWith(u"/"_s)) {
					pathStr += u"/"_s;
				}
				paths->add(pathStr);
			}
		}
	}

	return paths;
}

ResourcePackDisplay::CustomSelectEntry::CustomSelectEntry(
	ResourcePackDisplay* outer, ResourcePackDisplay::ResourcePack* pack, String text, Action* onSelect, bool localize)
	: SelectEntry(text, onSelect, localize), outer(outer), pack(pack) {}

String ResourcePackDisplay::CustomSelectEntry::toString() {
	if (pack->isEnabled()) {
		return SelectEntry::toString();
	} else {
		return u""_s;
	}
}

int ResourcePackDisplay::CustomSelectEntry::getColor(bool isSelected) {
	if (pack == ResourcePackDisplay::defaultPack) {
		return ListEntry::COL_UNSLCT;
	} else {
		return ListEntry::COL_SLCT;
	}
}

} // namespace minicraft
