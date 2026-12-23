#pragma once

#include "minicraft/screen/entry/ItemEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Item;

class ItemListing : public ItemEntry {
	String info;

public:
	ItemListing(Item* i, String text);
	void setText(String text);
	String toString() override;
};

} // namespace minicraft
