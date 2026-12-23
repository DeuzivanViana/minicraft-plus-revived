#include "minicraft/screen/entry/ItemListing.h"

#include "minicraft/item/Item.h"

namespace minicraft {

ItemListing::ItemListing(Item* i, String text) : ItemEntry(i) {
	setSelectable(false);
	this->info = text;
}

void ItemListing::setText(String text) {
	info = text;
}

String ItemListing::toString() {
	return u" "_s + info;
}

} // namespace minicraft
