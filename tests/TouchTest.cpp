#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/core/Action.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/touch/TouchArrangement.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/touch/TouchLayout.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
using platform::TouchPhase;

namespace {

struct Size {
	int width, height;
};
constexpr Size SIZES[] = {{1920, 1080}, {2160, 1080}, {2400, 1080}, {2048, 1536}, {1280, 720}};
constexpr TouchLayout::Button BUTTONS[] = {TouchLayout::Pad, TouchLayout::Main, TouchLayout::Menu, TouchLayout::Craft, TouchLayout::Pickup,
	TouchLayout::Drop, TouchLayout::Pause};

TouchLayout sidePanels(Size size, int margin, TouchLayout::Insets cutouts = {}) {
	return TouchLayout(size.width, size.height, TouchLayout::SidePanels, margin, cutouts, true);
}

bool overlap(TouchLayout::Rect a, TouchLayout::Rect b) {
	return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
}

/** A phone with the touch controls of the default settings. */
struct Phone {
	Phone() {
		platform::Window::show();
		platform::Window::pollEvents();
		Game::currentDisplay = nullptr;
		Game::setDisplay(nullptr);
		Game::input->releaseAll();
		Settings::setIdx(u"touchlayout"_s, 0);
		Settings::set(u"touchmargin"_s, box(4));
		TouchControls::setAvailable(true);
		TouchControls::update(2400, 1080, {});
	}
	~Phone() {
		TouchControls::releaseAll();
		TouchControls::setAvailable(false);
		Game::setDisplay(nullptr);
		Game::input->releaseAll();
	}
	void touch(int finger, TouchPhase phase, TouchLayout::Button button, float dx = 0, float dy = 0) {
		TouchLayout::Rect area = TouchControls::getLayout().getButtonArea(button);
		TouchControls::touch(finger, phase, area.x + area.width * (0.5f + dx), area.y + area.height * (0.5f + dy));
	}
	/** Touches a pixel of the game. */
	void touchGame(TouchPhase phase, int x, int y) {
		TouchLayout::Rect game = TouchControls::getLayout().getGameArea();
		TouchControls::touch(9, phase, game.x + (x + 0.5f) * game.width / 288, game.y + (y + 0.5f) * game.height / 192);
	}
	void tapGame(int x, int y) {
		touchGame(TouchPhase::Down, x, y);
		touchGame(TouchPhase::Up, x, y);
	}
	void tick() {
		TouchControls::tick();
		Game::input->tick();
	}
	bool down(const String& action) { return Game::input->inputDown(action); }
	bool pressed(const String& action) { return Game::input->inputPressed(action); }
};

/** A list of twenty lines that remembers the line that was confirmed. */
class ListDisplay : public Display {
public:
	int confirmed = -1;
	ListDisplay() : Display(true) {
		ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
		for (int i = 0; i < 20; i++) entries->add(new SelectEntry(u"Line "_s + i, lambda<Action>([=, this]() { confirmed = i; }), false));
		menus = Array<Menu*> {(new Menu::Builder(false, 0, RelPos::CENTER, entries))->setDisplayLength(8)->createMenu()};
	}
	Menu* menu() { return menus[0]; }
};

} // namespace

TEST(side_panels_never_cover_game) {
	for (Size size : SIZES)
		for (int margin = 0; margin <= 40; margin += 2) {
			TouchLayout layout = sidePanels(size, margin);
			TouchLayout::Rect game = layout.getGameArea();
			CHECK(game.width > size.width / 5);
			CHECK(std::abs(game.width * 192 - game.height * 288) <= 288 * 2);
			CHECK(game.x >= 0 && game.y >= 0 && game.x + game.width <= size.width && game.y + game.height <= size.height);
			for (auto button : BUTTONS) CHECK(!overlap(layout.getButtonArea(button), game));
		}
}

TEST(buttons_stay_on_screen_and_apart) {
	for (Size size : SIZES)
		for (int margin = 0; margin <= 40; margin += 2)
			for (auto mode : {TouchLayout::SidePanels, TouchLayout::FullScreen}) {
				TouchLayout layout(size.width, size.height, mode, margin, {}, true);
				for (auto button : BUTTONS) {
					TouchLayout::Rect area = layout.getButtonArea(button);
					CHECK(area.x >= 0 && area.y >= 0 && area.x + area.width <= size.width && area.y + area.height <= size.height);
					for (auto other : BUTTONS) CHECK(button == other || !overlap(area, layout.getButtonArea(other)));
				}
			}
}

TEST(side_panels_show_the_pc_view) {
	for (Size size : SIZES) CHECK_EQUAL(sidePanels(size, 4).getGameWidth(), 288);
	TouchLayout::Rect game = sidePanels({2400, 1080}, 4).getGameArea(); // A common phone needs no smaller game.
	CHECK(game.height >= 1078);
}

TEST(full_screen_keeps_height) {
	for (Size size : {Size {1920, 1080}, Size {2160, 1080}, Size {2400, 1080}}) {
		TouchLayout layout(size.width, size.height, TouchLayout::FullScreen, 4, {}, true);
		CHECK_EQUAL(layout.getGameArea().height, size.height);
		CHECK_EQUAL(layout.getGameArea().width, size.width);
		CHECK(std::abs(layout.getGameWidth() - size.width * 192 / size.height) <= 1);
	}
	CHECK_EQUAL(TouchLayout(2048, 1536, TouchLayout::FullScreen, 4, {}, true).getGameWidth(), 288); // Never less than on a PC
}

/** Draws the game for a screen of this width, and returns the space on the left and on the right of the black bar of the item. */
static std::pair<int, int> findItemBar(int windowWidth) {
	TouchControls::update(windowWidth, 1080, {});
	const int width = TouchControls::getLayout().getGameWidth();
	Screen* oldScreen = Renderer::screen;
	platform::Image* oldImage = Renderer::getImage();
	auto* image = new platform::Image(width, Renderer::HEIGHT);
	Renderer::setTarget(new Screen(image), image);
	Renderer::drawView(0, 0, 0);
	Renderer::setTarget(oldScreen, oldImage);
	const int row = (Renderer::HEIGHT - 4) * width;
	for (int x = 0, start = 0; x <= width; x++) {
		if (x < width && (image->getPixels()[row + x] & 0xFFFFFF) == 0) continue;
		if (x - start >= 100) return {start, width - x};
		start = x + 1;
	}
	return {-1, -1000};
}

TEST(wide_screens_show_the_land_up_to_the_edge) {
	test::createWorld(u"edge"_s);
	Phone phone;
	Settings::set(u"mode"_s, box(u"minicraft.settings.mode.creative"_s)); // Without darkness
	Renderer::readyToRenderGameplay = true;
	const int start = Game::player->x;
	for (int width : {426, 424, 384}) {
		auto* image = new platform::Image(width, Renderer::HEIGHT);
		Screen* oldScreen = Renderer::screen;
		platform::Image* oldImage = Renderer::getImage();
		Renderer::setTarget(new Screen(image), image);
		for (int step = 0; step < 16; step++) {
			Game::player->x = start + step;
			Renderer::drawView(0, 0, 0);
			int black = 0;
			for (int y = 30; y < 150; y++) black += (image->getPixels()[y * width + width - 1] & 0xFFFFFF) == 0;
			CHECK(black < 100);
		}
		Renderer::setTarget(oldScreen, oldImage);
	}
}

TEST(item_bar_is_in_the_middle) {
	test::createWorld(u"bar"_s);
	Phone phone;
	Settings::setIdx(u"touchlayout"_s, 1);
	Renderer::readyToRenderGameplay = true;
	Game::player->activeItem = nullptr;
	for (int width : {1620, 1920, 2160, 2400}) {
		auto [left, right] = findItemBar(width);
		CHECK(left > 0);
		CHECK(std::abs(left - right) <= 1);
	}
	CHECK_EQUAL(findItemBar(1620).first, 80); // Where the original game has it
	Settings::setIdx(u"touchlayout"_s, 0);
}

TEST(margin_moves_buttons) {
	TouchLayout near = sidePanels({2400, 1080}, 0), far = sidePanels({2400, 1080}, 20);
	CHECK(far.getButtonArea(TouchLayout::Pad).x > near.getButtonArea(TouchLayout::Pad).x);
	CHECK(far.getButtonArea(TouchLayout::Main).x < near.getButtonArea(TouchLayout::Main).x);
	CHECK(far.getButtonArea(TouchLayout::Pause).y > near.getButtonArea(TouchLayout::Pause).y);
	CHECK(far.getButtonArea(TouchLayout::Pad).y < near.getButtonArea(TouchLayout::Pad).y);
}

TEST(cutout_is_added_to_margin) {
	for (auto mode : {TouchLayout::SidePanels, TouchLayout::FullScreen}) {
		TouchLayout plain(2400, 1080, mode, 4, {}, true), cut(2400, 1080, mode, 4, {90, 0, 0, 0}, true);
		CHECK_EQUAL(cut.getButtonArea(TouchLayout::Pad).x, plain.getButtonArea(TouchLayout::Pad).x + 90);
		CHECK_EQUAL(cut.getButtonArea(TouchLayout::Main).x, plain.getButtonArea(TouchLayout::Main).x);
	}
}

TEST(move_and_attack_together) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Pad, 0.4f, 0);
	phone.touch(2, TouchPhase::Down, TouchLayout::Main);
	phone.tick();
	CHECK(phone.down(u"MOVE-RIGHT"_s));
	CHECK(!phone.down(u"MOVE-UP"_s) && !phone.down(u"MOVE-LEFT"_s) && !phone.down(u"MOVE-DOWN"_s));
	CHECK(phone.pressed(u"ATTACK"_s));
	phone.touch(2, TouchPhase::Up, TouchLayout::Main);
	phone.tick();
	CHECK(!phone.pressed(u"ATTACK"_s));
	CHECK(phone.down(u"MOVE-RIGHT"_s));
}

TEST(diagonal_pad) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Pad, -0.4f, -0.4f);
	phone.tick();
	CHECK(phone.down(u"MOVE-LEFT"_s) && phone.down(u"MOVE-UP"_s) && !phone.down(u"MOVE-RIGHT"_s) && !phone.down(u"MOVE-DOWN"_s));
	phone.touch(1, TouchPhase::Move, TouchLayout::Pad, 0, 0.4f);
	phone.tick();
	CHECK(!phone.down(u"MOVE-LEFT"_s) && !phone.down(u"MOVE-UP"_s) && phone.down(u"MOVE-DOWN"_s));
}

TEST(short_tap_is_not_lost) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Main);
	phone.touch(1, TouchPhase::Up, TouchLayout::Main);
	phone.tick();
	CHECK(phone.pressed(u"ATTACK"_s));
	phone.tick();
	CHECK(!phone.pressed(u"ATTACK"_s) && !phone.down(u"ATTACK"_s));
}

TEST(lifting_outside_releases) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Pad, 0.4f, 0);
	phone.tick();
	phone.touch(1, TouchPhase::Move, TouchLayout::Pad, 3, 0);
	phone.tick();
	CHECK(phone.down(u"MOVE-RIGHT"_s)); // The finger slid away, but still holds the pad.
	phone.touch(1, TouchPhase::Up, TouchLayout::Pad, 3, 0);
	phone.tick();
	CHECK(!phone.down(u"MOVE-RIGHT"_s));
}

TEST(cancel_releases_all) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Pad, 0.4f, 0);
	phone.touch(2, TouchPhase::Down, TouchLayout::Main);
	phone.tick();
	phone.touch(1, TouchPhase::Cancel, TouchLayout::Pad);
	phone.touch(2, TouchPhase::Cancel, TouchLayout::Main);
	phone.tick();
	CHECK(!phone.down(u"MOVE-RIGHT"_s) && !phone.down(u"ATTACK"_s) && !phone.pressed(u"ATTACK"_s));
}

TEST(hold_drop_drops_stack) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Drop);
	phone.touch(1, TouchPhase::Up, TouchLayout::Drop);
	phone.tick();
	CHECK(phone.pressed(u"DROP-ONE"_s) && !phone.pressed(u"DROP-STACK"_s));
	phone.tick();
	phone.touch(1, TouchPhase::Down, TouchLayout::Drop);
	int stacks = 0;
	for (int i = 0; i < 60; i++) {
		phone.tick();
		CHECK(!phone.pressed(u"DROP-ONE"_s));
		if (phone.pressed(u"DROP-STACK"_s)) stacks++;
	}
	phone.touch(1, TouchPhase::Up, TouchLayout::Drop);
	phone.tick();
	CHECK(!phone.pressed(u"DROP-ONE"_s));
	CHECK_EQUAL(stacks, 1);
}

TEST(tap_selects_then_confirms) {
	Phone phone;
	ListDisplay* list = new ListDisplay();
	Game::setDisplay(list);
	Updater::tick();
	int top = list->menu()->getBounds()->getTop();
	phone.tapGame(144, top + 3 * 8 + 4);
	for (int i = 0; i < 3; i++) Updater::tick();
	CHECK_EQUAL(list->menu()->getSelection(), 3);
	CHECK_EQUAL(list->confirmed, -1);
	int row = list->menu()->getDispSelection();
	phone.tapGame(144, top + row * 8 + 4);
	for (int i = 0; i < 3; i++) Updater::tick();
	CHECK_EQUAL(list->confirmed, 3);
}

TEST(drag_scrolls_menu) {
	Phone phone;
	ListDisplay* list = new ListDisplay();
	Game::setDisplay(list);
	Updater::tick();
	phone.touchGame(TouchPhase::Down, 144, 100);
	for (int y = 100; y >= 52; y -= 4) phone.touchGame(TouchPhase::Move, 144, y);
	phone.touchGame(TouchPhase::Up, 144, 52);
	for (int i = 0; i < 3; i++) Updater::tick();
	CHECK_EQUAL(list->menu()->getSelection(), 6);
	CHECK_EQUAL(list->confirmed, -1);
}

TEST(held_button_does_not_act_in_new_menu) {
	Phone phone;
	phone.touch(1, TouchPhase::Down, TouchLayout::Main);
	phone.tick();
	Game::setDisplay(new ListDisplay());
	Updater::tick();
	for (int i = 0; i < 60; i++) {
		Updater::tick();
		CHECK(!phone.pressed(u"SELECT"_s));
	}
}

TEST(controller_hides_controls) {
	Phone phone;
	CHECK(TouchControls::isVisible());
	TouchControls::controllerUsed();
	CHECK(!TouchControls::isVisible());
	TouchControls::update(2400, 1080, {});
	CHECK_EQUAL(TouchControls::getLayout().getGameArea().height, 1080);
	phone.touchGame(TouchPhase::Down, 1, 1);
	CHECK(TouchControls::isVisible());
	phone.touchGame(TouchPhase::Up, 1, 1);
}

TEST(hints_show_touch_buttons) {
	String key = Game::input->getMapping(u"menu"_s);
	{
		Phone phone;
		CHECK(!Game::input->getMapping(u"menu"_s).equals(key));
	}
	CHECK_EQUAL(Game::input->getMapping(u"menu"_s), key);
}

TEST(text_field_opens_keyboard) {
	Phone phone;
	Game::setDisplay(new ListDisplay());
	Updater::tick();
	CHECK(!TouchControls::isTyping());
	Game::setDisplay(new WorldGenDisplay());
	Updater::tick();
	CHECK(TouchControls::isTyping());
	const int bottom = Game::getDisplay()->getTypingBottom(); // The name of the world is in the upper half.
	CHECK(bottom > 16 && bottom < Screen::h * 2 / 3);
}

TEST(keyboard_hides_no_field_of_multiplayer) {
	Phone phone;
	Game::setDisplay(new MultiplayerDisplay());
	Updater::tick();
	int last = 0;
	for (int i = 0; i < 3; i++) { // Name, address and code
		CHECK(TouchControls::isTyping());
		const int bottom = Game::getDisplay()->getTypingBottom();
		CHECK(bottom > last && bottom < Screen::h / 2 - 8);
		last = bottom;
		Game::input->setAction(u"cursor-down"_s, true);
		phone.tick();
		Game::getDisplay()->tick(Game::input);
		Game::input->setAction(u"cursor-down"_s, false);
		phone.tick();
	}
}

TEST(fast_typing_keeps_letters) {
	for (char16_t c : u"word"_s.toCharArray()) Game::input->keyTyped(c); // The keyboard of a phone sends whole words.
	Game::input->tick();
	CHECK_EQUAL(Game::input->addKeyTyped(u""_s, nullptr), u"word"_s);
}

TEST(settings_are_saved) {
	Settings::setIdx(u"touchlayout"_s, 1);
	Settings::set(u"touchmargin"_s, box(12));
	new Save();
	SaveWriter::waitUntilIdle();
	Settings::setIdx(u"touchlayout"_s, 0);
	Settings::set(u"touchmargin"_s, box(4));
	new Load(true, true);
	CHECK_EQUAL(Settings::getIdx(u"touchlayout"_s), 1);
	CHECK_EQUAL(unbox<int>(Settings::get(u"touchmargin"_s)), 12);
	Settings::setIdx(u"touchlayout"_s, 0);
	Settings::set(u"touchmargin"_s, box(4));
	new Save();
	SaveWriter::waitUntilIdle();
}

TEST(random_touches_do_not_crash) {
	test::createWorld(u"touch"_s);
	Renderer::readyToRenderGameplay = true;
	Phone phone;
	Random random(3);
	for (int tick = 0; tick < 3000 && Renderer::readyToRenderGameplay && Game::running; tick++) {
		if (tick % 500 == 0) Settings::setIdx(u"touchlayout"_s, random.nextInt(2));
		auto phase = static_cast<TouchPhase>(random.nextInt(4));
		TouchControls::touch(random.nextInt(3), phase, random.nextFloat() * 2500 - 50, random.nextFloat() * 1180 - 50);
		if (tick % 100 == 0) Game::player->activeItem = Items::getAll()->get(random.nextInt(Items::getAll()->size()))->copy();
		Updater::tick();
		if (tick % 10 == 0) Renderer::render(); // Goes back to the size of the test window
		else TouchControls::update(2400, 1080, {60, 0, 0, 0});
		if (Game::player->health <= 5) Game::player->health = 10;
	}
	Game::running = true;
	Settings::setIdx(u"touchlayout"_s, 0);
}

/** The interface mod, whose buttons are in other places. */
static void loadInterfaceMod() {
	namespace fs = std::filesystem;
	const fs::path mods = fs::path(Game::gameDir.toUtf8()) / "mods";
	fs::create_directories(mods);
	fs::copy(TEST_INTERFACE_MOD, mods / "interface", fs::copy_options::recursive);
	ContentMods::reloadAll();
	CHECK_EQUAL(ContentMods::getAll()->get(0)->error, u""_s);
}

TEST(mods_arrange_the_touch_buttons) {
	loadInterfaceMod();
	Phone phone;
	for (int mode : {0, 1}) {
		Settings::setIdx(u"touchlayout"_s, mode);
		for (Size size : SIZES) {
			TouchControls::update(size.width, size.height, {});
			const TouchLayout& layout = TouchControls::getLayout();
			CHECK(layout.isStick());
			CHECK_EQUAL(layout.getExtraCount(), 1);
			for (auto button : BUTTONS) {
				const TouchLayout::Rect area = layout.getButtonArea(button);
				CHECK(area.x >= 0 && area.y >= 0 && area.x + area.width <= size.width && area.y + area.height <= size.height);
				CHECK(!overlap(area, layout.getExtraArea(0)));
				if (mode == 0) CHECK(!overlap(area, layout.getGameArea()));
				for (auto other : BUTTONS) CHECK(button == other || !overlap(area, layout.getButtonArea(other)));
			}
			CHECK(TouchControls::render() != nullptr);
		}
	}
	Settings::setIdx(u"touchlayout"_s, 0);
	TouchControls::update(2400, 1080, {});
	phone.touch(1, TouchPhase::Down, TouchLayout::Pad);
	phone.tick();
	CHECK(!phone.down(u"MOVE-RIGHT"_s));
	phone.touch(1, TouchPhase::Move, TouchLayout::Pad, 0.3f, 0);
	phone.tick();
	CHECK(phone.down(u"MOVE-RIGHT"_s));
	const TouchLayout::Rect chat = TouchControls::getLayout().getExtraArea(0);
	TouchControls::touch(2, TouchPhase::Down, chat.x + 5, chat.y + 5);
	phone.tick();
	CHECK(phone.pressed(u"INTERFACE/CHAT"_s));
	CHECK(phone.down(u"MOVE-RIGHT"_s));
	TouchControls::releaseAll();
	std::filesystem::remove_all(std::filesystem::path(Game::gameDir.toUtf8()) / "mods/interface");
	ContentMods::reloadAll();
	TouchControls::update(2400, 1080, {});
	CHECK(!TouchControls::getLayout().isStick()); // Without the mod, all is as before.
}

TEST(wrong_touch_buttons_of_mods_are_refused) {
	auto refuse = [](const std::string& json, const std::string& reason) {
		std::string message = "accepted";
		try {
			TouchArrangement::read(new JSONObject(String::fromUtf8(json)), u"test"_s);
		} catch (Exception* e) {
			message = e->getMessage().toUtf8();
		}
		if (message.find(reason) == std::string::npos) CHECK_EQUAL(message, reason);
	};
	auto buttons = [](const std::string& pause, const std::string& more = "") {
		return R"({"fullScreen": {"stick": {"corner": "bottom-left", "size": 60}, "buttons": [
			{"button": "attack", "corner": "bottom-right", "size": 40}, {"button": "pickup", "corner": "bottom-right", "x": 50, "size": 20},
			{"button": "drop", "corner": "bottom-right", "x": 80, "size": 20}, {"button": "craft", "corner": "top-right", "x": 80, "size": 20},
			{"button": "inventory", "corner": "top-right", "x": 50, "size": 20}, {"button": "actions", "corner": "top-right", "width": 60, "height": 16})" + pause + more + "]}}";
	};
	const std::string pause = R"(, {"button": "pause", "corner": "top-left", "size": 20})";
	refuse(buttons(pause), "accepted");
	refuse(buttons(""), "The button \"pause\" is missing");
	refuse(buttons(pause, pause), "is there twice");
	refuse(buttons(R"(, {"button": "pause", "corner": "top-left", "x": 300, "size": 20})"), "outside of the screen");
	refuse(buttons(R"(, {"button": "pause", "corner": "bottom-left", "x": 30, "y": 30, "size": 20})"), "on top of each other");
	refuse(buttons(pause, R"(, {"key": "../x", "icon": "Book", "corner": "top-left", "x": 40, "size": 20})"), "name of a key");
	refuse(buttons(pause, R"(, {"key": "a", "corner": "top-left", "x": 40, "size": 20})"), "needs an \"icon\"");
	refuse(buttons(pause, R"(, {"button": "fly", "corner": "top-left", "x": 40, "size": 20})"), "There is no button \"fly\"");
	refuse(buttons(R"(, {"button": "pause", "corner": "middle", "size": 20})"), "\"corner\" has to be");
}
