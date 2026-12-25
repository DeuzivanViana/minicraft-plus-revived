#include "minicraft/screen/TitleDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/VersionInfo.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/BookItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ui/MenuLayout.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/network/Network.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/BookDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/OptionsMainMenuDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/LinkEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/BookData.h"

namespace minicraft {

Random* TitleDisplay::random = nullptr;
Array<String> TitleDisplay::splashes;

void TitleDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	random = new Random();
	splashes = Array<String> {u"Secret Splash!"_s, u"Happy birthday Minicraft!"_s, u"Now with skins!"_s, u"Now with better fishing!"_s,
		u"Now with better tools!"_s, u"Now with better chests!"_s, u"Now with better dungeons!"_s, u"Only on PlayMinicraft.com!"_s,
		u"Playminicraft.com is the bomb!"_s, u"The Wiki is weak! Help it!"_s, u"Notch is Awesome!"_s, u"Dillyg10 is cool as Ice!"_s,
		u"Shylor is the man!"_s, u"Chris J is great with portals!"_s, u"AntVenom loves cows! Honest!"_s,
		u"You should read Antidious Venomi!"_s, u"Keep calm!"_s, u"Get him, Paul!"_s, u"Forty-Two!"_s, u"Kill Creeper, get Gunpowder!"_s,
		u"Kill Cow, get Beef!"_s, u"Kill Zombie, get Cloth!"_s, u"Kill Slime, get Slime!"_s, u"Kill Skeleton, get Bones!"_s,
		u"Kill Sheep, get Wool!"_s, u"Kill Pig, get Porkchop!"_s, u"Gold > Iron"_s, u"Gem > Gold"_s, u"Story? Uhh..."_s,
		u"Infinite terrain? What's that?"_s, u"Windows? I prefer Doors!"_s, u"2.5D FTW!"_s, u"3rd dimension not included!"_s,
		u"Null not included"_s, u"Mouse not included!"_s, u"No spiders included!"_s, u"No chickens included!"_s, u"Grab your friends!"_s,
		u"Creepers included!"_s, u"Skeletons included!"_s, u"Knights included!"_s, u"Snakes included!"_s, u"Cows included!"_s,
		u"Sheep included!"_s, u"Pigs included!"_s, u"Bigger Worlds!"_s, u"World types!"_s, u"World themes!"_s, u"Milk is an idea!"_s,
		u"So we back in the mine,"_s, u"Pickaxe swinging from side to side"_s, u"In search of Gems!"_s,
		u"Life itself suspended by a thread"_s, u"Gimmie a bucket!"_s, u"Farming with water!"_s, u"Get the High-Score!"_s,
		u"Potions ftw!"_s, u"Beds ftw!"_s, u"Defeat the Air Wizard!"_s, u"Conquer the Dungeon!"_s, u"One down, one to go..."_s,
		u"Loom + Wool = String!"_s, u"String + Wood = Rod!"_s, u"Sand + Gunpowder = TNT!"_s, u"Sleep at Night!"_s, u"Farm at Day!"_s,
		u"Explanation Mark!"_s, u"!sdrawkcab si sihT"_s, u"This is forwards!"_s, u"Why is this blue?"_s, u"Green is a nice color!"_s,
		u"Red is my favorite color!"_s, u"Punch the Moon!"_s, u"This is String qq!"_s, u"Why?"_s, u"hello down there!"_s,
		u"That guy is such a sly fox!"_s, u"Hola señor!"_s, u"Sonic Boom!"_s, u"Hakuna Matata!"_s, u"One truth prevails!"_s, u"Awesome!"_s,
		u"Sweet!"_s, u"Great!"_s, u"Cool!"_s, u"Radical!"_s, u"011011000110111101101100!"_s, u"001100010011000000110001!"_s,
		u"011010000110110101101101?"_s, u"...zzz..."_s, u"They were too redundant"_s, u"Echoed whispers..."_s, u"Of knights and men"_s,
		u"Death before dishonor!"_s};
}

/** A mod can arrange the entries, but not the two lines above them, which `checkVersion` changes. */
static Array<ListEntry*> arrange(Array<ListEntry*> entries) {
	List<ListEntry*>* menu = new ArrayList<ListEntry*>();
	for (int i = 2; i < entries.length; i++) {
		menu->add(entries[i]);
	}
	menu = MenuLayout::arrange(u"title"_s, menu);
	menu->add(0, entries[0]);
	menu->add(1, entries[1]);
	return menu->toArray(newArray<ListEntry*>(0));
}

TitleDisplay::TitleDisplay()
	: Display(true, false,
		  Array<Menu*> {
			  (new Menu::Builder(false, 2, RelPos::CENTER,
				   arrange(Array<ListEntry*> {new StringEntry(u"minicraft.displays.title.display.checking"_s, Color::BLUE), new BlankEntry(),
					   new SelectEntry(u"minicraft.displays.title.play"_s, lambda<Action>([=]() {
						   if (WorldSelectDisplay::getWorldNames()->size() > 0) {
							   Game::setDisplay(new Display(true,
								   Array<Menu*> {
									   (new Menu::Builder(false, 2, RelPos::CENTER,
											Array<ListEntry*> {new SelectEntry(u"minicraft.displays.title.play.load_world"_s,
																   lambda<Action>([=]() { Game::setDisplay(new WorldSelectDisplay()); })),
												new SelectEntry(u"minicraft.displays.title.play.new_world"_s,
													lambda<Action>([=]() { Game::setDisplay(new WorldGenDisplay()); }))}))
										   ->createMenu()}));
						   } else {
							   Game::setDisplay(new WorldGenDisplay());
						   }
					   })),
					   new SelectEntry(u"minicraft.displays.multiplayer"_s,
						   lambda<Action>([=]() { Game::setDisplay(new MultiplayerDisplay()); })),
					   new SelectEntry(u"minicraft.display.options_display"_s,
						   lambda<Action>([=]() { Game::setDisplay(new OptionsMainMenuDisplay()); })),
					   new SelectEntry(u"minicraft.displays.skin"_s, lambda<Action>([=]() { Game::setDisplay(new SkinDisplay()); })),
					   new SelectEntry(
						   u"minicraft.displays.achievements"_s, lambda<Action>([=]() { Game::setDisplay(new AchievementsDisplay()); })),
					   new SelectEntry(u"minicraft.displays.title.help"_s, lambda<Action>([=]() {
						   Game::setDisplay(new Display(true,
							   Array<Menu*> {
								   (new Menu::Builder(false, 1, RelPos::CENTER,
										Array<ListEntry*> {new BlankEntry(),
											new SelectEntry(u"minicraft.displays.title.help.instructions"_s, lambda<Action>([=]() {
												Game::setDisplay(new BookDisplay(BookData::instructions->collect()));
											})),
											new SelectEntry(u"minicraft.displays.title.help.storyline_guide"_s, lambda<Action>([=]() {
												Game::setDisplay(new BookDisplay(BookData::storylineGuide->collect()));
											})),
											new SelectEntry(u"minicraft.displays.title.help.about"_s,
												lambda<Action>([=]() { Game::setDisplay(new BookDisplay(BookData::about->collect())); })),
											new SelectEntry(u"minicraft.displays.title.help.credits"_s, lambda<Action>([=]() {
												Game::setDisplay(new BookDisplay(BookData::credits->collect()));
											}))}))
									   ->setTitle(u"minicraft.displays.title.help"_s)
									   ->createMenu()}));
					   })),
					   new SelectEntry(u"minicraft.displays.title.quit"_s, lambda<Action>([=]() { Game::quit(); }))})))
				  ->setPositioning(new Point(Screen::w / 2, Screen::h * 3 / 5), RelPos::CENTER)
				  ->createMenu()}) {}

void TitleDisplay::init(Display* parent) {
	Display::init(nullptr); // The TitleScreen never has a parent.

	Host::stop();
	Renderer::readyToRenderGameplay = false;

	// Check version
	checkVersion();

	LocalDateTime* time = LocalDateTime::now();
	if (time->getMonth() == Month::DECEMBER) {
		if (time->getDayOfMonth() == 19) {
			rand = 1;
		}
	} else {
		rand = random->nextInt(splashes.length - 2) + 2;
	}

	Game::levels = newArray<Level*>(Game::levels.length);

	if (Game::player == nullptr) {
		// Was online, need to reset player
		World::resetGame(false);
	}
}

void TitleDisplay::checkVersion() {
	if (!platform::Http::isAvailable()) {
		menus[0]->updateEntry(0, new BlankEntry());
		return;
	}
	VersionInfo* latestVersion = Network::getLatestVersion();
	if (latestVersion == nullptr) {
		Network::findLatestVersion(lambda<Action>([=, this]() { checkVersion(); }));
	} else {
		if (latestVersion->version->compareTo(Game::VERSION) > 0) {
			menus[0]->updateEntry(0, new StringEntry(Localization::getLocalized(u"minicraft.displays.title.display.new_version"_s,
														 Array<Object*> {box(latestVersion->releaseName)}),
										 Color::GREEN));
			menus[0]->updateEntry(1,
				new LinkEntry(Color::CYAN, Localization::getLocalized(u"minicraft.displays.title.select_to_download"_s, Array<Object*>()),
					latestVersion->releaseUrl,
					Localization::getLocalized(
						u"minicraft.displays.title.link_to_version"_s, Array<Object*> {box(latestVersion->releaseUrl)})));
		} else if (latestVersion->releaseName.length() > 0) {
			menus[0]->updateEntry(0, new StringEntry(u"minicraft.displays.title.display.latest_already"_s, Color::DARK_GRAY, true));
		} else {
			menus[0]->updateEntry(0, new StringEntry(u"minicraft.displays.title.display.cannot_check"_s, Color::RED, true));
		}
	}
}

void TitleDisplay::tick(InputHandler* input) {
	if (input->getMappedKey(u"F3-r"_s)->isClicked()) {
		rand = random->nextInt(splashes.length - 3) + 3;
	}

	Display::tick(input);
}

void TitleDisplay::render(Screen* screen) {
	Display::render(screen);

	MinicraftImage* sheet = Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Gui, u"title"_s);
	int h = sheet->height / 8;               // Height of squares (on the spritesheet)
	int w = sheet->width / 8;                // Width of squares (on the spritesheet)
	int xo = (Screen::w - sheet->width) / 2; // X location of the title
	int yo = 26 - sheet->height / 2;         // Y location of the title

	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			screen->render(xo + x * 8, yo + y * 8, x, y, 0, sheet);
		}
	}

	bool isblue = splashes[rand].contains(u"blue"_s);
	bool isGreen = splashes[rand].contains(u"Green"_s);
	bool isRed = splashes[rand].contains(u"Red"_s);

	if (reverse) {
		count--;
		if (count == 0) {
			reverse = false;
		}
	} else {
		count++;
		if (count == 25) {
			reverse = true;
		}
	}

	/// This isn't as complicated as it looks. It just gets a color based off of count, which oscilates between 0 and 25.
	int bcol = 5 - count / 5; // This number ends up being between 1 and 5, inclusive.
	int splashColor = isblue ? Color::BLUE : isRed ? Color::RED : isGreen ? Color::GREEN : Color::get(1, bcol * 51, bcol * 51, bcol * 25);

	Font::drawCentered(splashes[rand], screen, (Screen::h / 2) - 44, splashColor);

	Font::draw(Localization::getLocalized(u"minicraft.displays.title.display.version"_s, Array<Object*> {Game::VERSION}), screen, 1, 1,
		Color::get(1, 51));

	String upString = Localization::getLocalized(u"minicraft.displays.title.display.help.0"_s,
		Array<Object*> {box(Game::input->getMapping(u"cursor-up"_s)), box(Game::input->getMapping(u"cursor-down"_s))});
	String selectString = Localization::getLocalized(
		u"minicraft.displays.title.display.help.1"_s, Array<Object*> {box(Game::input->getMapping(u"select"_s))});
	String exitString =
		Localization::getLocalized(u"minicraft.displays.title.display.help.2"_s, Array<Object*> {box(Game::input->getMapping(u"exit"_s))});

	Font::drawCentered(upString, screen, Screen::h - 30, Color::DARK_GRAY);
	Font::drawCentered(selectString, screen, Screen::h - 20, Color::DARK_GRAY);
	Font::drawCentered(exitString, screen, Screen::h - 10, Color::DARK_GRAY);
}

} // namespace minicraft
