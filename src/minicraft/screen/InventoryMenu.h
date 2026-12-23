#pragma once

#include "minicraft/screen/ItemListMenu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class Entity;
class InputHandler;
class Inventory;
class RelPos;

class InventoryMenu : public ItemListMenu {
	RelPos* entryPos = nullptr; // Used for copy constructor
	String title;               // Used for copy constructor
	Inventory* inv = nullptr;
	Entity* holder = nullptr;
	bool creativeInv = false;
	Action* onStackUpdateListener = nullptr; // The length of the entry shown may change when there is an update to the stack.

public:
	InventoryMenu(Entity* holder, Inventory* inv, String title, RelPos* entryPos, Action* onStackUpdateListener);
	InventoryMenu(Entity* holder, Inventory* inv, String title, RelPos* entryPos, bool creativeInv);
	InventoryMenu(Entity* holder, Inventory* inv, String title, RelPos* entryPos, bool creativeInv, Action* onStackUpdateListener);
	explicit InventoryMenu(InventoryMenu* model);
	void tick(InputHandler* input) override;
	void removeSelectedEntry() override;
};

} // namespace minicraft
