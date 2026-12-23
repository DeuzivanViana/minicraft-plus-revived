#include "minicraft/screen/InfoDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

InfoDisplay::InfoDisplay()
	: Display(Array<Menu*> {
		  (new Menu::Builder(true, 4, RelPos::LEFT,
			   arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, false,
				   Array<String> {u"----------------------------"_s,
					   Localization::getLocalized(u"minicraft.displays.info.display.time"_s, Array<Object*> {box(getTimeString())}),
					   Localization::getLocalized(
						   u"minicraft.displays.info.display.score"_s, Array<Object*> {box(Game::player->getScore())}),
					   u"----------------------------"_s,
					   Localization::getLocalized(u"minicraft.displays.info.display.exit_help"_s,
						   Array<Object*> {box(Game::input->getMapping(u"select"_s)), box(Game::input->getMapping(u"exit"_s))})}))))
			  ->setTitle(u"minicraft.displays.info.title"_s)
			  ->setTitlePos(RelPos::TOP_LEFT)
			  ->setPositioning(new Point(MinicraftImage::boxWidth, MinicraftImage::boxWidth), RelPos::BOTTOM_RIGHT)
			  ->createMenu()}) {}

void InfoDisplay::tick(InputHandler* input) {
	if (input->inputPressed(u"select"_s) || input->inputPressed(u"exit"_s)) {
		Game::exitDisplay();
	}
}

String InfoDisplay::getTimeString() {
	int seconds = Updater::gameTime / Updater::normSpeed;
	int minutes = seconds / 60;
	int hours = minutes / 60;
	minutes %= 60;
	seconds %= 60;

	String timeString;
	if (hours > 0) {
		timeString = hours + u"h"_s + (minutes < 10 ? u"0"_s : u""_s) + minutes + u"m"_s;
	} else {
		timeString = minutes + u"m "_s + (seconds < 10 ? u"0"_s : u""_s) + seconds + u"s"_s;
	}

	return timeString;
}

} // namespace minicraft
