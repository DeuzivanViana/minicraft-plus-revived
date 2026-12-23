#include "minicraft/screen/PlayDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

PlayDisplay::PlayDisplay()
	: Display(true, true,
		  Array<Menu*> {(new Menu::Builder(false, 2, RelPos::CENTER,
							 Array<ListEntry*> {new StringEntry(u"Game Mode"_s, Color::YELLOW), new BlankEntry(), new BlankEntry(),
								 new SelectEntry(u"Singleplayer"_s, lambda<Action>([=]() {
									 if (WorldSelectDisplay::getWorldNames()->size() > 0) {
										 Game::setDisplay(new Display(true,
											 Array<Menu*> {(new Menu::Builder(false, 2, RelPos::CENTER,
																Array<ListEntry*> {new SelectEntry(u"Load World"_s, lambda<Action>([=]() {
																					   Game::setDisplay(new WorldSelectDisplay());
																				   })),
																	new SelectEntry(u"New World"_s, lambda<Action>([=]() {
																		Game::setDisplay(new WorldGenDisplay());
																	}))}))
													 ->createMenu()}));
									 } else {
										 Game::setDisplay(new WorldGenDisplay());
									 }
								 })),
								 new SelectEntry(u"Multiplayer"_s, lambda<Action>([=]() { Game::setDisplay(new MultiplayerDisplay()); }))}))
				  ->createMenu()}) {}

} // namespace minicraft
