#include "minicraft/screen/SkinDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

LinkedHashMap<String, Array<Array<SpriteLinker::LinkedSprite*>>>* SkinDisplay::skins = nullptr;
ArrayList<String>* SkinDisplay::defaultSkins = nullptr;
MinicraftImage* SkinDisplay::defaultSheet = nullptr;
File* SkinDisplay::FOLDER_LOCATION = nullptr;
String SkinDisplay::selectedSkin;

void SkinDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();
	Renderer::initClass();
	Logging::initClass();
	CrashHandler::ErrorInfo::ErrorType::initClass();
	SpriteLinker::SpriteType::initClass();

	skins = new LinkedHashMap<String, Array<Array<SpriteLinker::LinkedSprite*>>>();
	defaultSkins = new ArrayList<String>();
	FOLDER_LOCATION = new File(Game::gameDir + u"/skins"_s);

	// Load the default sprite sheet.
	defaultSheet = Renderer::loadDefaultSkinSheet();

	// These are all the generic skins. To add one, just add an entry in this list.
	defaultSkins->add(u"minicraft.skin.paul"_s);
	defaultSkins->add(u"minicraft.skin.paul_cape"_s);
	defaultSkins->add(u"minicraft.skin.minecraft_steve"_s);
	defaultSkins->add(u"minicraft.skin.minecraft_alex"_s);
	selectedSkin = defaultSkins->get(0);

	Logging::RESOURCEHANDLER_SKIN->debug(box(u"Refreshing skins."_s));
	refreshSkins();
}

SkinDisplay::SkinDisplay()
	: Display(true, true,
		  Array<Menu*> {(new Menu::Builder(false, 2, RelPos::CENTER, Array<ListEntry*>()))
				  ->setDisplayLength(8)
				  ->setSelectable(true)
				  ->setPositioning(new Point(Screen::w / 2, Screen::h * 3 / 5), RelPos::CENTER)
				  ->createMenu()}) {
	thread = new SkinDisplay::WatcherThread(this);
	refreshSkins();
	refreshEntries();
	menus[0]->setSelection((new ArrayList<String>(skins->keySet()))->indexOf(selectedSkin));
}

void SkinDisplay::refreshSkins() {
	Renderer::spriteLinker->clearSkins();
	skins->clear();

	// Pointing the keys to the default sheet,
	Renderer::spriteLinker->setSkin(u"skin.minicraft.skin.paul"_s, defaultSheet);
	Renderer::spriteLinker->setSkin(u"skin.minicraft.skin.paul_cape"_s, defaultSheet);
	Renderer::spriteLinker->setSkin(u"skin.minicraft.skin.minecraft_steve"_s, defaultSheet);
	Renderer::spriteLinker->setSkin(u"skin.minicraft.skin.minecraft_alex"_s, defaultSheet);

	skins->put(u"minicraft.skin.paul"_s, Mob::compileMobSpriteAnimations(0, 0, u"skin.minicraft.skin.paul"_s));
	skins->put(u"minicraft.skin.paul_cape"_s, Mob::compileMobSpriteAnimations(0, 4, u"skin.minicraft.skin.paul_cape"_s));
	skins->put(u"minicraft.skin.minecraft_steve"_s, Mob::compileMobSpriteAnimations(0, 8, u"skin.minicraft.skin.minecraft_steve"_s));
	skins->put(u"minicraft.skin.minecraft_alex"_s, Mob::compileMobSpriteAnimations(0, 12, u"skin.minicraft.skin.minecraft_alex"_s));

	// Create folder, and see if it was successful.
	if (FOLDER_LOCATION->mkdirs()) {
		Logging::RESOURCEHANDLER_SKIN->info(u"Created skin folder at {}."_s, Array<Object*> {FOLDER_LOCATION});
	}

	// Read and add the .png file to the skins list.
	ArrayList<File*>* files = new ArrayList<File*>();
	for (String skinPath : Objects::requireNonNull(FOLDER_LOCATION->list())) {
		if (skinPath.endsWith(u".png"_s)) {
			files->add(new File(FOLDER_LOCATION, skinPath));
		}
	}

	refreshSkinFiles(files);
}

void SkinDisplay::refreshEntries() {
	List<ListEntry*>* l = new ArrayList<ListEntry*>();
	for (String s : *skins->keySet()) {
		l->add(new SelectEntry(s, lambda<Action>([=, this]() { confirmExit(); })));
	}

	menus[0]->setEntries(l);
	menus[0]->setSelection(menus[0]->getSelection());
}

void SkinDisplay::releaseSkins() {
	for (String skin : *(new ArrayList<String>(skins->keySet()))) {
		if (!defaultSkins->contains(skin) && !skin.equals(selectedSkin)) {
			Renderer::spriteLinker->setSkin(u"skin."_s + skin, nullptr);
			if (skins->containsKey(skin)) {
				for (Array<SpriteLinker::LinkedSprite*> a : skins->remove(skin)) {
					for (SpriteLinker::LinkedSprite* b : a) {
						try {
							b->destroy();
						} catch (DestroyFailedException* e) {
							(void)e;
							Logging::RESOURCEHANDLER_SKIN->trace(e);
						}
					}
				}
			}
		}
	}
}

void SkinDisplay::refreshSkinFiles(List<File*>* files) {
	for (File* file : *files) {
		String skinPath = file->getName();
		String name = skinPath.substring(0, skinPath.length() - 4);
		if (file->exists()) {
			try {
				platform::Image* img = platform::ImageFile::read(platform::ByteStream::open(file->toPath()));
				MinicraftImage::validateImageDimension(img);
				MinicraftImage::validateImageDimension(img, 64, 32);
				MinicraftImage* sheet = new MinicraftImage(img, 64, 32);
				Renderer::spriteLinker->setSkin(u"skin."_s + name, sheet);
				skins->put(name, Mob::compileMobSpriteAnimations(0, 0, u"skin."_s + name));
			} catch (IOException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_SKIN->error(
					u"Could not read image at path {}. The file is probably missing or formatted wrong."_s, Array<Object*> {box(skinPath)});
			} catch (SecurityException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_SKIN->error(
					u"Access to file located at {} was denied. Check if game is given permission."_s, Array<Object*> {box(skinPath)});
			} catch (MinicraftImage::MinicraftImageRequestOutOfBoundsException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_SKIN->warn(
					u"Potentially incompatible image at {}:\nSource: width {}; height {}\nRequested: width {}; height {}"_s,
					Array<Object*> {box(skinPath), box(e->getSourceWidth()), box(e->getSourceHeight()), box(e->getRequestedWidth()),
						box(e->getRequestedHeight())});
			} catch (MinicraftImage::MinicraftImageDimensionIncompatibleException* e) {
				(void)e;
				Logging::RESOURCEHANDLER_SKIN->warn(u"Potentially incompatible image at {}:\nSource: width {}; height {}"_s,
					Array<Object*> {box(skinPath), box(e->getWidth()), box(e->getHeight())});
			}
		} else {
			Renderer::spriteLinker->setSkin(u"skin."_s + name, nullptr);
			if (skins->containsKey(name)) {
				for (Array<SpriteLinker::LinkedSprite*> a : skins->remove(name)) {
					for (SpriteLinker::LinkedSprite* b : a) {
						try {
							b->destroy();
						} catch (DestroyFailedException* e) {
							(void)e;
							Logging::RESOURCEHANDLER_SKIN->trace(e);
						}
					}
				}
			}
		}
	}
}

void SkinDisplay::confirmExit() {
	Game::exitDisplay();
	selectedSkin = (new ArrayList<String>(skins->keySet()))->get(menus[0]->getSelection());

	// Achieve Fashion Show:
	AchievementsDisplay::setAchievement(true, u"minicraft.achievement.skin"_s, true);

	// Tell the player to apply changes.
	if (Game::player != nullptr) {
		Game::player->updateSprites();
	}

	// Save the selected skin.
	new Save();
}

void SkinDisplay::onExit() {
	thread->close();
	releaseSkins();
}

void SkinDisplay::tick(InputHandler* input) {
	Display::tick(input);
}

void SkinDisplay::render(Screen* screen) {
	Display::render(screen);
	step++;

	// Title.
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.skin"_s, Array<Object*>()), screen, 16, Color::WHITE);

	int xOffset = Screen::w / 2 - 8; // Put this in the center of the screen
	int yOffset = 40;                // Player sprite Y position

	int spriteIndex = (step / 40) % 8; // 9 = 8 Frames for sprite

	// Render preview of skin.
	SpriteLinker::LinkedSprite* sprite = (new ArrayList<Array<Array<SpriteLinker::LinkedSprite*>>>(skins->values()))
											 ->get(menus[0]->getSelection())[spriteIndex / 2][spriteIndex % 2];
	screen->render(xOffset, yOffset, sprite);

	// Help text.
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.resource_packs.display.help.move"_s,
						   Array<Object*> {box(Game::input->getMapping(u"cursor-down"_s)), box(Game::input->getMapping(u"cursor-up"_s))}),
		screen, Screen::h - 17, Color::DARK_GRAY);
	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.skin.display.help.select"_s,
						   Array<Object*> {box(Game::input->getMapping(u"SELECT"_s)), box(Game::input->getMapping(u"EXIT"_s))}),
		screen, Screen::h - 9, Color::DARK_GRAY);
}

String SkinDisplay::getSelectedSkin() {
	return selectedSkin;
}

void SkinDisplay::setSelectedSkin(String selectedSkin) {
	SkinDisplay::selectedSkin = selectedSkin;
}

Array<Array<Array<SpriteLinker::LinkedSprite*>>> SkinDisplay::getSkinAsMobSprite() {
	Array<Array<Array<SpriteLinker::LinkedSprite*>>> mobSprites = newArray<Array<Array<SpriteLinker::LinkedSprite*>>>(2);

	if (!skins->keySet()->contains(selectedSkin)) {
		selectedSkin = defaultSkins->get(0);
	}
	if (defaultSkins->contains(selectedSkin)) {
		mobSprites[0] = Mob::compileMobSpriteAnimations(0, defaultSkins->indexOf(selectedSkin) * 4, u"skin."_s + selectedSkin);
		mobSprites[1] = Mob::compileMobSpriteAnimations(0, defaultSkins->indexOf(selectedSkin) * 4 + 2, u"skin."_s + selectedSkin);
	} else {
		mobSprites[0] = Mob::compileMobSpriteAnimations(0, 0, u"skin."_s + selectedSkin);
		mobSprites[1] = Mob::compileMobSpriteAnimations(0, 2, u"skin."_s + selectedSkin);
	}

	return mobSprites;
}

SkinDisplay::WatcherThread::WatcherThread(SkinDisplay* outer) : Thread(u"Skin File Watcher"_s), outer(outer) {
	try {
		watcher = new platform::DirectoryWatcher(FOLDER_LOCATION->toPath());
	} catch (IOException* e) {
		(void)e;
		CrashHandler::errorHandle(e, new CrashHandler::ErrorInfo(u"Unable to Watch File"_s,
										 CrashHandler::ErrorInfo::ErrorType::UNHANDLEABLE, u"Unable to create file water service."_s));
	}

	start();
	Logging::RESOURCEHANDLER_SKIN->debug(box(u"WatcherThread started."_s));
}

void SkinDisplay::WatcherThread::run() {
	while (running) {
		try {
			ArrayList<File*>* files = new ArrayList<File*>();
			Thread::sleep((int64_t)500);
			for (Path* path : *watcher->poll()) {
				files->add(path->toFile());
			}

			if (files->size() > 0) {
				Logging::RESOURCEHANDLER_SKIN->debug(box(u"Refreshing resource packs."_s));
				refreshSkinFiles(files);
				outer->refreshEntries();
			}
		} catch (InterruptedException* e) {
			(void)e;
			Logging::RESOURCEHANDLER_SKIN->trace(box(u"File watcher terminated."_s));
			return;
		}
	}

	Logging::RESOURCEHANDLER_SKIN->trace(box(u"File watcher terminated."_s));
}

void SkinDisplay::WatcherThread::close() {
	running = false;
}

} // namespace minicraft
