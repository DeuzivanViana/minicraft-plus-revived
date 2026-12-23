#include "minicraft/screen/entry/LinkEntry.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/TempDisplay.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "platform/Platform.h"

namespace minicraft {

bool LinkEntry::checkedDesktop = false;
bool LinkEntry::canBrowse = false;

LinkEntry::LinkEntry(int color, String urlText) : LinkEntry(color, urlText, urlText, false) {}

LinkEntry::LinkEntry(int color, String text, String url) : LinkEntry(color, text, url, true) {}

LinkEntry::LinkEntry(int color, String text, String url, String failMsg) : LinkEntry(color, text, url, failMsg, true) {}

LinkEntry::LinkEntry(int color, String text, String url, bool localize)
	: LinkEntry(color, text, url, Localization::getLocalized(u"Go to"_s, Array<Object*>()) + u": "_s + url, localize) {}

LinkEntry::LinkEntry(int color, String text, String url, String failMsg, bool localize)
	: SelectEntry(text, lambda<Action>([=]() {
		  if (!checkedDesktop) {
			  checkedDesktop = true;
			  canBrowse = platform::Desktop::canBrowse();
		  }

		  if (canBrowse) {
			  // try to open the download link directly from the browser.
			  try {
				  Game::setDisplay(new TempDisplay(3000, false, true,
					  Array<Menu*> {(new Menu::Builder(true, 0, RelPos::CENTER,
										 Array<ListEntry*> {new StringEntry(Localization::getLocalized(openMsg, Array<Object*>()))}))
							  ->createMenu()}));
				  platform::Desktop::browse(url);
			  } catch (IOException* e) {
				  (void)e;
				  Logger::tag(u"Network"_s)->error(box(u"Could not parse LinkEntry url \""_s + url + u"\" into valid URI:"_s));
				  e->printStackTrace();
				  canBrowse = false;
			  }
		  }

		  if (!canBrowse) {
			  Game::setDisplay(new PopupDisplay((PopupDisplay::PopupConfig*)nullptr, Array<String> {failMsg}));
		  }
	  }),
		  localize) {
	// try to open the download link directly from the browser.

	this->color = color;
}

int LinkEntry::getColor(bool isSelected) {
	return color;
}

} // namespace minicraft
