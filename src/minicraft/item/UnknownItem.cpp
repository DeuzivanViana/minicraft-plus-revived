#include "minicraft/item/UnknownItem.h"

#include "minicraft/gfx/SpriteLinker.h"

namespace minicraft {

UnknownItem::UnknownItem(String reqName) : StackableItem(reqName, SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item)) {}

UnknownItem* UnknownItem::copy() {
	return new UnknownItem(getName());
}

} // namespace minicraft
