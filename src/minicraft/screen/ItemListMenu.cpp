#include "minicraft/screen/ItemListMenu.h"

#include "minicraft/gfx/Point.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ItemEntry.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

Menu::Builder* ItemListMenu::getBuilder() {
	return getBuilder(RelPos::LEFT);
}

Menu::Builder* ItemListMenu::getBuilder(RelPos* entryPos) {
	return (new Menu::Builder(true, 0, entryPos, Array<ListEntry*>()))
		->setPositioning(new Point(9, 9), RelPos::BOTTOM_RIGHT)
		->setDisplayLength(9)
		->setSelectable(true)
		->setScrollPolicies(1, false)
		->setSearcherBar(true);
}

ItemListMenu::ItemListMenu(Menu::Builder* b, Array<ItemEntry*> entries, String title)
	: Menu(b->setEntries(arrayCast<ListEntry*>(entries))->setTitle(title)->createMenu()) {}

ItemListMenu::ItemListMenu(Array<ItemEntry*> entries, String title) : ItemListMenu(getBuilder(), entries, title) {}

} // namespace minicraft
