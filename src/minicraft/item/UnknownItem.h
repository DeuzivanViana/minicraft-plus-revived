#pragma once

#include "minicraft/item/StackableItem.h"
#include "runtime/Runtime.h"

namespace minicraft {

class UnknownItem : public StackableItem {
public:
	explicit UnknownItem(String reqName);
	UnknownItem* copy() override;
};

} // namespace minicraft
