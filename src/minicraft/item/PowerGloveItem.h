#pragma once

#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

class PowerGloveItem : public Item {
public:
	PowerGloveItem();
	PowerGloveItem* copy() override;
};

} // namespace minicraft
