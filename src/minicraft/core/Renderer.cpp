#include "minicraft/core/Renderer.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Initializer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Ellipsis.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/item/WateringCanItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModEvent.h"
#include "minicraft/mod/ui/HudPart.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/SignDisplayMenu.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/util/Logging.h"
#include "minicraft/util/Quest.h"
#include "platform/Platform.h"

namespace minicraft {

int Renderer::HEIGHT = 192;
int Renderer::WIDTH = 288;
float Renderer::SCALE = 3;
Screen* Renderer::screen = nullptr;
SpriteLinker* Renderer::spriteLinker = nullptr;
platform::Image* Renderer::image = nullptr;
int Renderer::topRightInset = 0;
bool Renderer::readyToRenderGameplay = false;
bool Renderer::showDebugInfo = false;
SignDisplayMenu* Renderer::signDisplayMenu = nullptr;
Ellipsis* Renderer::ellipsis = nullptr;
int Renderer::potionRenderOffset = 0;
SpriteLinker::LinkedSprite* Renderer::hudSheet = nullptr;

void Renderer::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();

	spriteLinker = new SpriteLinker();
	ellipsis = new Ellipsis::SmoothEllipsis(new Ellipsis::DotUpdater::TickUpdater());
}

/** The color next to the game, behind the touch controls. */
static constexpr int PANEL_COLOR = 0x0C0C1C;
/** The black bar with the item in the hand. */
static constexpr int ITEM_BAR_WIDTH = 16 * 8;

Renderer::Renderer() {}

MinicraftImage* Renderer::loadDefaultSkinSheet() {
	MinicraftImage* skinsSheet = nullptr;
	try {
		// These set the sprites to be used.
		skinsSheet = MinicraftImage::createDefaultCompatible(
			platform::ImageFile::read(Objects::requireNonNull(platform::Resources::open(u"/resources/textures/skins.png"_s))));
	} catch (NullPointerException* e) {
		(void)e;
		// If a provided ByteStream has no name. (in practice meaning it cannot be found.)
		CrashHandler::crashHandle(e, new CrashHandler::ErrorInfo(u"Sprite Sheet Not Found"_s,
										 CrashHandler::ErrorInfo::ErrorType::UNEXPECTED, true, u"A sprite sheet was not found."_s));
		return nullptr;
	} catch (IOException* e) {
		(void)e;
		// If there is an error reading the file.
		CrashHandler::crashHandle(e, new CrashHandler::ErrorInfo(u"Sprite Sheet Could Not be Loaded"_s,
										 CrashHandler::ErrorInfo::ErrorType::UNEXPECTED, true, u"Could not load a sprite sheet."_s));
		return nullptr;
	} catch (IllegalArgumentException* e) {
		(void)e;
		// If there is an error reading the file.
		CrashHandler::crashHandle(e, new CrashHandler::ErrorInfo(u"Sprite Sheet Could Not be Loaded"_s,
										 CrashHandler::ErrorInfo::ErrorType::UNEXPECTED, true, u"Could not load a sprite sheet."_s));
		return nullptr;
	} catch (MinicraftImage::MinicraftImageDimensionIncompatibleException* e) {
		(void)e;
		// If there is an error reading the file.
		CrashHandler::crashHandle(e, new CrashHandler::ErrorInfo(u"Sprite Sheet Could Not be Loaded"_s,
										 CrashHandler::ErrorInfo::ErrorType::UNEXPECTED, true, u"Could not load a sprite sheet."_s));
		return nullptr;
	}

	return skinsSheet;
}

void Renderer::initScreen() {
	image = new platform::Image(WIDTH, HEIGHT);
	screen = new Screen(image);
	//lightScreen = new Screen();

	hudSheet = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);
}

void Renderer::resize() {
	int width = platform::Window::getWidth();
	int height = platform::Window::getHeight();
	platform::Window::Area safe = platform::Window::getSafeArea();
	TouchControls::update(width, height, {safe.x, safe.y, width - safe.x - safe.width, height - safe.y - safe.height});

	const TouchLayout& layout = TouchControls::getLayout();
	SCALE = (float)layout.getGameArea().height / HEIGHT;
	if (screen != nullptr && image->getWidth() != layout.getGameWidth()) {
		image = new platform::Image(layout.getGameWidth(), HEIGHT);
		screen = new Screen(image);
	}
}

void Renderer::render() {
	if (screen == nullptr) {
		return;
	} // No point in this if there's no gui... :P

	resize();
	const TouchLayout::Insets insets = TouchControls::getLayout().getGameInsets();
	drawView(insets.left, insets.right, TouchControls::getTopRightInset());

	// Draw the image on the window.
	const TouchLayout::Rect area = TouchControls::getLayout().getGameArea();
	const bool showControls = TouchControls::isVisible();
	platform::Window::present(image, {area.x, area.y, area.width, area.height}, showControls ? TouchControls::render() : nullptr,
		showControls ? PANEL_COLOR : 0);

	// Screen capturing.
	if (Updater::screenshot > 0) {
		(new File(gameDir + u"/screenshots/"_s))->mkdirs();
		int count = 1;
		LocalDateTime* datetime = LocalDateTime::now();
		String stamp = DateTimeFormatter::ofPattern(u"yyyy-MM-dd_HH.mm.ss"_s)->format(datetime);
		File* file = new File(String::format(u"%s/screenshots/%s.png"_s, Array<Object*> {box(gameDir), box(stamp)}));
		while (file->exists()) {
			file = new File(String::format(u"%s/screenshots/%s_%s.png"_s, Array<Object*> {box(gameDir), box(stamp), box(count)}));
			count++;
		}

		try {
			// A blank image as same as the canvas
			platform::Image* img = new platform::Image(platform::Window::getWidth(), platform::Window::getHeight());
			img->drawImage(image, area.x, area.y, area.width, area.height); // The same scaling as the one on the window
			platform::ImageFile::writePng(img, file);
			Logging::PLAYER->info(u"Saved screenshot as {}."_s, Array<Object*> {box(file->getName())});
		} catch (IOException* e) {
			(void)e;
			CrashHandler::errorHandle(e);
		}

		Updater::screenshot--;
	}
}

void Renderer::setTarget(Screen* newScreen, platform::Image* newImage) {
	screen = newScreen;
	image = newImage;
}

void Renderer::drawView(int left, int right, int topRight) {
	topRightInset = topRight;
	screen->clear(0);

	// The world and the status bars use the whole image, while the displays always have the size of the PC version.
	const int fullWidth = image->getWidth();
	const int side = (fullWidth - WIDTH) / 2;

	if (readyToRenderGameplay) {
		screen->setArea(0, fullWidth);
		renderLevel();
		if (player->renderGUI) {
			screen->setArea(left, fullWidth - left - right);
			renderGui();
			screen->setArea(side, WIDTH);
			if (signDisplayMenu != nullptr) {
				signDisplayMenu->render(screen);
			}
		}
	}

	if (currentDisplay != nullptr) {
		// Renders menu, if present.
		if (currentDisplay->coversWideScreen()) {
			screen->setArea(0, fullWidth);
		} else {
			screen->setArea(side, WIDTH);
		}
		currentDisplay->render(screen);
	}

	if (!platform::Window::hasFocus() && Host::getCurrent() == nullptr) {
		screen->setArea(side, WIDTH);
		renderFocusNagger();
	} // Calls the renderFocusNagger() method, which creates the "Click to Focus" message.

	screen->setArea(0, WIDTH);

	// Flushes the screen to the renderer.
	screen->flush();
}

void Renderer::renderLevel() {
	Level* level = levels[currentLevel];
	if (level == nullptr) {
		return;
	}

	int xScroll = player->x - Screen::w / 2;       // Scrolls the screen in the x axis.
	int yScroll = player->y - (Screen::h - 8) / 2; // Scrolls the screen in the y axis.

	// Stop scrolling if the screen is at the ...
	// if (xScroll < 0) xScroll = 0; // ...Left border.
	// if (yScroll < 0) yScroll = 0; // ...Top border.
	// if (xScroll > (level.w << 4) - Screen.w) xScroll = (level.w << 4) - Screen.w; // ...Right border.
	// if (yScroll > (level.h << 4) - Screen.h) yScroll = (level.h << 4) - Screen.h; // ...Bottom border.
	if (currentLevel > 3) { // If the current level is higher than 3 (which only the sky level (and dungeon) is)
		MinicraftImage* cloud = spriteLinker->getSheet(SpriteLinker::SpriteType::Tile, u"cloud_background"_s);
		for (int y = 0; y < 28; y++) {
			for (int x = 0; x <= Screen::w / 8 + 1; x++) {
				// Creates the background for the sky (and dungeon) level:
				screen->render(x * 8 - ((xScroll / 4) & 7), y * 8 - ((yScroll / 4) & 7), 0, 0, 0, cloud);
			}
		}
	}

	level->renderBackground(screen, xScroll, yScroll); // Renders current level background
	level->renderSprites(screen, xScroll, yScroll);    // Renders level sprites on screen

	// This creates the darkness in the caves
	if ((currentLevel != 3 || Updater::tickCount < Updater::dayLength / 4 || Updater::tickCount > Updater::dayLength / 2)
		&& !isMode(u"minicraft.settings.mode.creative"_s)) {
		int brightnessMultiplier =
			player->potioneffects->containsKey(PotionType::Light)
				? 12
				: 8; // Brightens all light sources by a factor of 1.5 when the player has the Light potion effect. (8 above is normal)
		level->renderLight(screen, xScroll, yScroll,
			brightnessMultiplier); // Finds (and renders) all the light from objects (like the player, lanterns, and lava).
		screen->overlay(currentLevel, xScroll, yScroll); // Overlays the light screen over the main screen.
	}
}

void Renderer::renderHeldItem(int bar) {
	const HudPart part("held");
	if (!part.isVisible()) {
		return;
	}
	if (!isMode(u"minicraft.settings.mode.creative"_s) || player->activeItem != nullptr) {
		for (int x = 0; x < ITEM_BAR_WIDTH; x += 8) {
			screen->render(bar + x, Screen::h - 8, 5, 2, 0, hudSheet->getSheet());
		}
	}

	// Shows active item sprite and name in bottom toolbar.
	if (player->activeItem != nullptr) {
		player->activeItem->renderHUD(screen, bar, Screen::h - 8, Color::WHITE);
	}

	// This checks if the player is holding a bow, and shows the arrow counter accordingly.
	if (instanceOf<ToolItem>(player->activeItem)) {
		if (cast<ToolItem>(player->activeItem)->type == ToolType::Bow) {
			int ac = player->getInventory()->count(Items::arrowItem);
			// "^" is an infinite symbol.
			if (isMode(u"minicraft.settings.mode.creative"_s) || ac >= 10000) {
				Font::drawBackground(u"\tx^"_s, screen, bar + 4, Screen::h - 16);
			} else {
				Font::drawBackground(u"\tx"_s + ac, screen, bar + 4, Screen::h - 16);
			}
			// Displays the arrow icon
			screen->render(bar + 4, Screen::h - 16, 4, 1, 0, hudSheet->getSheet());
		}
	}

	// TOOL DURABILITY STATUS
	if (instanceOf<ToolItem>(player->activeItem)) {
		// Draws the text
		ToolItem* tool = cast<ToolItem>(player->activeItem);
		int dura = divide(tool->dur * 100, tool->maxDur);
		int green = toInt(dura * 2.55f); // Let duration show as normal.
		Font::drawBackground(dura + u"%"_s, screen, bar + 84, Screen::h - 16, Color::get(1, 255 - green, green, 0));
	}

	// WATERING CAN CONTAINER STATUS
	if (instanceOf<WateringCanItem>(player->activeItem)) {
		// Draws the text
		WateringCanItem* tin = cast<WateringCanItem>(player->activeItem);
		int dura = divide(tin->content * 100, tin->CAPACITY);
		int green = toInt(dura * 2.55f); // Let duration show as normal.
		Font::drawBackground(dura + u"%"_s, screen, bar + 84, Screen::h - 16, Color::get(1, 255 - green, green, 0));
	}
}

void Renderer::renderGui() {
	// This draws the black square where the selected item would be if you were holding it
	// It is in the middle, between the hearts and the hunger, also when the screen is wider than on a PC.
	const int bar = (Screen::w - ITEM_BAR_WIDTH) / 2;
	renderHeldItem(bar);

	ArrayList<String>* permStatus = new ArrayList<String>();
	if (Updater::saving) {
		permStatus->add(Localization::getLocalized(
			u"minicraft.display.gui.perm_status.saving"_s, Array<Object*> {box(Math::round(LoadingDisplay::getPercentage()))}));
	}
	if (Bed::sleeping()) {
		permStatus->add(Localization::getLocalized(u"minicraft.display.gui.perm_status.sleeping"_s, Array<Object*>()));
	}
	if (Bed::inBed(player)) {
		permStatus->add(Localization::getLocalized(
			u"minicraft.display.gui.perm_status.sleep_cancel"_s, Array<Object*> {box(input->getMapping(u"exit"_s))}));
	}

	if (permStatus->size() > 0) {
		FontStyle* style =
			(new FontStyle(Color::WHITE))->setYPos(Screen::h / 2 - 25)->setRelTextPos(RelPos::TOP)->setShadowType(Color::DARK_GRAY, false);

		Font::drawParagraph(permStatus, screen, style, 1);
	}

	// NOTIFICATIONS

	Updater::updateNoteTick = false;
	if (permStatus->size() == 0 && notifications->size() > 0) {
		Updater::updateNoteTick = true;
		if (notifications->size() > 3) { // Only show 3 notifs max at one time; erase old notifs.
			notifications = notifications->subList(notifications->size() - 3, notifications->size());
		}

		if (Updater::notetick > 180) { // Display time per notification.
			notifications->remove(0);
			Updater::notetick = 0;
		}
		List<String>* print = new ArrayList<String>();
		for (String n : *notifications) {
			for (String l : Font::getLines(n, Screen::w, Screen::h, 0)) {
				print->add(l);
			}
		}

		// Draw each current notification, with shadow text effect.
		FontStyle* style = (new FontStyle(Color::WHITE))
							   ->setShadowType(Color::DARK_GRAY, false)
							   ->setYPos(Screen::h * 2 / 5)
							   ->setRelTextPos(RelPos::TOP, false);
		if (const HudPart part("notifications"); part.isVisible()) {
			Font::drawParagraph(print, screen, style, 0);
		}
	}

	// SCORE MODE ONLY:
	if (const HudPart part("score"); part.isVisible() && isMode(u"minicraft.settings.mode.score"_s)) {
		int seconds = toInt(Math::ceil(Updater::scoreTime / (double)Updater::normSpeed));
		int minutes = seconds / 60;
		int hours = minutes / 60;
		minutes %= 60;
		seconds %= 60;

		int timeCol = 0;
		if (Updater::scoreTime >= 18000) {
			timeCol = Color::get(0, 555);
		} else if (Updater::scoreTime >= 3600) {
			timeCol = Color::get(330, 555);
		} else {
			timeCol = Color::get(400, 555);
		}

		Font::draw(Localization::getLocalized(u"minicraft.display.gui.score.time_left"_s,
					   Array<Object*> {hours > 0 ? (Object*)box(hours + u"h "_s) : (Object*)box(u""_s), box(minutes), box(seconds)}),
			screen, Screen::w / 2 - 9 * 8, 2, timeCol);

		String scoreString =
			Localization::getLocalized(u"minicraft.display.gui.score.current_score"_s, Array<Object*> {box(player->getScore())});
		Font::draw(scoreString, screen, Screen::w - Font::textWidth(scoreString) - 2 - topRightInset, 3 + 8, Color::WHITE);

		if (player->getMultiplier() > 1) {
			int multColor = player->getMultiplier() < Player::MAX_MULTIPLIER ? Color::get(-1, 540) : Color::RED;
			String mult = u"X"_s + player->getMultiplier();
			Font::draw(mult, screen, Screen::w - Font::textWidth(mult) - 2 - topRightInset, 4 + 2 * 8, multColor);
		}
	}

	// This renders the potions overlay
	if (const HudPart part("effects"); part.isVisible() && player->showpotioneffects && player->potioneffects->size() > 0) {
		Array<MapEntry<PotionType*, Integer>*> effects = player->potioneffects->entrySet()->toArray();

		// The key is potion type, value is remaining potion duration.
		if (!player->simpPotionEffects) {
			for (int i = 0; i < effects.length; i++) {
				PotionType* pType = effects[i]->getKey();
				int pTime = effects[i]->getValue() / Updater::normSpeed;
				int minutes = pTime / 60;
				int seconds = pTime % 60;
				Font::drawBackground(Localization::getLocalized(u"minicraft.display.gui.potion_effects.hide_hint"_s,
										 Array<Object*> {box(input->getMapping(u"potionEffects"_s))}),
					screen, 180, 9);
				Font::drawBackground(Localization::getLocalized(u"minicraft.display.gui.potion_effects.potion_dur"_s,
										 Array<Object*> {pType, box(minutes), box(seconds)}),
					screen, 180, 17 + i * Font::textHeight() + potionRenderOffset, pType->dispColor);
			}
		} else {
			for (int i = 0; i < effects.length; i++) {
				PotionType* pType = effects[i]->getKey();
				Font::drawBackground(
					pType->toString().substring(0, 1), screen, Screen::w - 17 - topRightInset - (effects.length - 1 - i) * 8, 9, pType->dispColor);
			}
		}
	}

	// This is the status icons, like health hearts, stamina bolts, and hunger "burgers".
	if (!isMode(u"minicraft.settings.mode.creative"_s)) {
		{
			const HudPart part("hearts");
			for (int i = 1; i <= 30 && part.isVisible(); i++) {
				// Renders your current red default hearts, golden hearts for 20 HP, obsidian hearts for 30 HP, or black hearts for damaged health.
				if (i < 11) {
					screen->render((i - 1) * 8, Screen::h - 16, 0, 1, 0, hudSheet->getSheet()); // Empty Hearts
				}
				if (i < player->health + 1 && i < 11) {
					screen->render((i - 1) * 8, Screen::h - 16, 0, 0, 0, hudSheet->getSheet()); // Red Hearts
				}
				if (i < player->health + 1 && i < 21 && i >= 11) {
					screen->render((i - 11) * 8, Screen::h - 16, 0, 2, 0, hudSheet->getSheet()); // Yellow Hearts
				}
				if (i < player->health + 1 && i >= 21) {
					screen->render((i - 21) * 8, Screen::h - 16, 0, 3, 0, hudSheet->getSheet()); // Obsidian Hearts
				}
			}
		}
		for (int i = 0; i < Player::maxStat; i++) {
			// Renders armor
			int armor = player->armor * Player::maxStat / Player::maxArmor;
			if (const HudPart part("armor"); part.isVisible() && i <= armor && player->curArmor != nullptr) {
				screen->render(i * 8, Screen::h - 24, player->curArmor->sprite);
			}

			if (const HudPart part("stamina"); !part.isVisible()) {
				// A mod shows it in another way.
			} else if (player->staminaRechargeDelay > 0) {
				// Creates the white/gray blinking effect when you run out of stamina.
				if (player->staminaRechargeDelay / 4 % 2 == 0) {
					screen->render(i * 8, Screen::h - 8, 1, 2, 0, hudSheet->getSheet());
				} else {
					screen->render(i * 8, Screen::h - 8, 1, 1, 0, hudSheet->getSheet());
				}
			} else {
				// Renders your current stamina, and uncharged gray stamina.
				if (i < player->stamina) {
					screen->render(i * 8, Screen::h - 8, 1, 0, 0, hudSheet->getSheet());
				} else {
					screen->render(i * 8, Screen::h - 8, 1, 1, 0, hudSheet->getSheet());
				}
			}

			// Renders hunger
			if (const HudPart part("hunger"); !part.isVisible()) {
				// A mod shows it in another way.
			} else if (i < player->hunger) {
				screen->render(i * 8 + (Screen::w - 80), Screen::h - 16, 2, 0, 0, hudSheet->getSheet());
			} else {
				screen->render(i * 8 + (Screen::w - 80), Screen::h - 16, 2, 1, 0, hudSheet->getSheet());
			}
		}
	}

	// Renders the bossbar
	if (const HudPart part("boss"); part.isVisible() && !player->isRemoved()) {
		if (AirWizard::active && (player->getLevel()->depth == 1)) {
			AirWizard* boss = AirWizard::entity;
			renderBossbar(toInt((((float)boss->health) / boss->maxHealth) * 100), u"Air wizard"_s);
		} else if (ObsidianKnight::active && (player->getLevel()->depth == -4)) {
			ObsidianKnight* boss = ObsidianKnight::entity;
			renderBossbar(toInt((((float)boss->health) / boss->maxHealth) * 100), u"Obsidian Knight"_s);
		} else if (ModCreature* boss = ModCreature::find(player->getLevel(), nullptr)) {
			int percent = Math::max(0, toInt(static_cast<float>(boss->health) / boss->maxHealth * 100));
			renderBossbar(percent, Localization::getLocalized(boss->getKind()->name, Array<Object*>()));
		} else if (ModEvent* event = ModEvent::getCurrent(); event != nullptr && event->getLevel() == player->getLevel()) {
			renderBossbar(event->getPercentLeft(), event->getTitle());
		}
	}

	TutorialDisplayHandler::render(screen);
	if (const HudPart part("quests"); part.isVisible()) {
		renderQuestsDisplay();
	}
	PlayerInterface::current->hudWidth = Screen::w;
	if (PlayerInterface::current->hud != nullptr) {
		PlayerInterface::current->hud->render(screen);
	}
	renderDebugInfo();
}

void Renderer::renderBossbar(int length, String title) {
	int x = (Screen::w - 192) / 2; // In the middle, also when the screen is wider than on a PC
	int y = Screen::h / 8 - 24;

	int max_bar_length = 100;
	int bar_length = length; // Bossbar size.

	int INACTIVE_BOSSBAR = 4; // sprite x position
	int ACTIVE_BOSSBAR = 5;   // sprite x position

	screen->render(x + (max_bar_length * 2), y, 0, INACTIVE_BOSSBAR, 1, hudSheet->getSheet()); // left corner

	// The middle
	for (int bx = 0; bx < max_bar_length; bx++) {
		for (int by = 0; by < 1; by++) {
			screen->render(x + bx * 2, y + by * 8, 3, INACTIVE_BOSSBAR, 0, hudSheet->getSheet());
		}
	}

	screen->render(x - 5, y, 0, ACTIVE_BOSSBAR, 0, hudSheet->getSheet()); // right corner

	for (int bx = 0; bx < bar_length; bx++) {
		for (int by = 0; by < 1; by++) {
			screen->render(x + bx * 2, y + by * 8, 3, ACTIVE_BOSSBAR, 0, hudSheet->getSheet());
		}
	}

	Font::drawCentered(title, screen, y + 8, Color::WHITE);
}

void Renderer::renderQuestsDisplay() {
	if (!TutorialDisplayHandler::inQuests()) {
		return;
	}
	if (!unbox<bool>(Settings::get(u"showquests"_s))) {
		return;
	}

	bool expanding = player->questExpanding > 0;
	int length = expanding ? 5 : 2;
	ArrayList<ListEntry*>* questsShown = new ArrayList<ListEntry*>();
	HashSet<Quest*>* quests = QuestsDisplay::getDisplayableQuests();
	for (Quest* q : *quests) {
		Quest::QuestSeries* series = q->getSeries();

		questsShown->add(
			!expanding
				? (ListEntry*)(new StringEntry(Localization::getLocalized(q->key, Array<Object*>()), Color::WHITE, false))
				: (ListEntry*)(new StringEntry(
					  q->shouldAllCriteriaBeCompleted() && q->getTotalNumCriteria() > 1
						  ? String::format(u"%s (%d/%d)"_s, Array<Object*> {box(Localization::getLocalized(series->key, Array<Object*>())),
																box(q->getNumCriteriaCompleted()), box(q->getTotalNumCriteria())})
						  : Localization::getLocalized(series->key, Array<Object*>()),
					  Color::WHITE, false)));

		if (questsShown->size() >= length) {
			break;
		}
	}

	if (questsShown->size() > 0) {
		potionRenderOffset = 9 + (Math::min(questsShown->size(), 3)) * 8 + 8 * 2;
		(new Menu::Builder(true, 0, RelPos::RIGHT, questsShown))
			->setPositioning(new Point(Screen::w - 9 - topRightInset, 9), RelPos::BOTTOM_LEFT)
			->setTitle(u"Quests"_s)
			->createMenu()
			->render(screen);
	} else {
		potionRenderOffset = 0;
	}
}

void Renderer::renderDebugInfo() {
	// Should not localize debug info.

	int textcol = Color::WHITE;

	if (showDebugInfo) { // Renders show debug info on the screen.
		ArrayList<String>* info = new ArrayList<String>();
		info->add(u"VERSION: "_s + VERSION);
		info->add(Initializer::fra + u" fps"_s);
		info->add(u"Day tiks: "_s + Updater::tickCount + u" ("_s + Updater::getTime() + u")"_s);
		info->add((Updater::normSpeed * Updater::gamespeed) + u" tps"_s);

		info->add(u"walk spd: "_s + player->moveSpeed);
		info->add(u"X: "_s + (player->x >> 4) + u"-"_s + (player->x % 16));
		info->add(u"Y: "_s + (player->y >> 4) + u"-"_s + (player->y % 16));
		if (levels[currentLevel] != nullptr) {
			info->add(u"Tile: "_s + levels[currentLevel]->getTile(player->x >> 4, player->y >> 4)->name);
		}
		if (isMode(u"minicraft.settings.mode.score"_s)) {
			info->add(u"Score: "_s + player->getScore());
		}

		if (levels[currentLevel] != nullptr) {
			info->add(u"Mob Cnt: "_s + levels[currentLevel]->mobCount + u"/"_s + levels[currentLevel]->maxMobCount);
		}

		// Displays number of chests left, if on dungeon level.
		if (levels[currentLevel] != nullptr && currentLevel == 5) {
			if (levels[5]->chestCount > 0) {
				info->add(u"Chests: "_s + levels[5]->chestCount);
			} else {
				info->add(u"Chests: Complete!"_s);
			}
		}

		info->add(u"Hunger stam: "_s + player->getDebugHunger());
		if (player->armor > 0) {
			info->add(u"Armor: "_s + player->armor);
			info->add(u"Dam buffer: "_s + player->armorDamageBuffer);
		}

		if (levels[currentLevel] != nullptr) {
			info->add(u"Seed: "_s + levels[currentLevel]->getSeed());
		}

		FontStyle* style = (new FontStyle(textcol))->setShadowType(Color::BLACK, true)->setXPos(1);
		style->setYPos(2);
		Font::drawParagraph(info, screen, style, 2);
	}
}

void Renderer::renderFocusNagger() {
	String msg = u"Click to focus!"_s; // The message when you click off the screen.

	Updater::paused = true;                          // Perhaps paused is only used for this.
	int xx = (Screen::w - Font::textWidth(msg)) / 2; // The width of the box
	int yy = (HEIGHT - 8) / 2;                       // The height of the box
	int w = msg.length();                            // Length of message in characters.
	int h = 1;

	// Renders the four corners of the box
	screen->render(xx - 8, yy - 8, 0, 6, 0, hudSheet->getSheet());
	screen->render(xx + w * 8, yy - 8, 0, 6, 1, hudSheet->getSheet());
	screen->render(xx - 8, yy + 8, 0, 6, 2, hudSheet->getSheet());
	screen->render(xx + w * 8, yy + 8, 0, 6, 3, hudSheet->getSheet());

	// Renders each part of the box...
	for (int x = 0; x < w; x++) {
		screen->render(xx + x * 8, yy - 8, 1, 6, 0, hudSheet->getSheet()); // ...Top part
		screen->render(xx + x * 8, yy + 8, 1, 6, 2, hudSheet->getSheet()); // ...Bottom part
	}
	for (int y = 0; y < h; y++) {
		screen->render(xx - 8, yy + y * 8, 2, 6, 0, hudSheet->getSheet());     // ...Left part
		screen->render(xx + w * 8, yy + y * 8, 2, 6, 1, hudSheet->getSheet()); // ...Right part
	}

	// The middle
	for (int x = 0; x < w; x++) {
		screen->render(xx + x * 8, yy, 3, 6, 0, hudSheet->getSheet());
	}

	// Renders the focus nagger text with a flash effect...
	if ((Updater::tickCount / 20) % 2 == 0) {
		// ...Medium yellow color
		Font::draw(msg, screen, xx, yy, Color::get(1, 153));
	} else {
		// ...Bright yellow color
		Font::draw(msg, screen, xx, yy, Color::get(5, 255));
	}
}

} // namespace minicraft
