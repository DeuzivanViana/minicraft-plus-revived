#pragma once

#include "minicraft/screen/Menu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ItemEntry;
class RelPos;

class ItemListMenu : public Menu {
public:
	static Menu::Builder* getBuilder();
	static Menu::Builder* getBuilder(RelPos* entryPos);
	ItemListMenu(Menu::Builder* b, Array<ItemEntry*> entries, String title);
	ItemListMenu(Array<ItemEntry*> entries, String title);
};

} // namespace minicraft
