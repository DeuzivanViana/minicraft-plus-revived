#pragma once

#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

/** Takes the place of an item of a mod that is not installed. It does nothing, and is saved as it was loaded. */
class MissingItem : public Item {
	String data;

public:
	/** Creates it from the text of a save, like `calamity/blade_50`. */
	explicit MissingItem(String data);
	String getData() override;
	MissingItem* copy() override;
};

} // namespace minicraft
