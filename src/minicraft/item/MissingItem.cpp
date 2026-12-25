#include "minicraft/item/MissingItem.h"

namespace minicraft {

MissingItem::MissingItem(String data) : Item(data.contains(u"_"_s) ? data.substring(0, data.indexOf(u"_"_s)) : data), data(data) {}

String MissingItem::getData() {
	return data;
}

MissingItem* MissingItem::copy() {
	return new MissingItem(data);
}

} // namespace minicraft
