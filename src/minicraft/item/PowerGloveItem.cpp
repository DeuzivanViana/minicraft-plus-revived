#include "minicraft/item/PowerGloveItem.h"

namespace minicraft {

PowerGloveItem::PowerGloveItem() : Item(u"Power Glove"_s) {}

PowerGloveItem* PowerGloveItem::copy() {
	return new PowerGloveItem();
}

} // namespace minicraft
