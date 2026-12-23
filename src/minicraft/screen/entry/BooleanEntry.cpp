#include "minicraft/screen/entry/BooleanEntry.h"

#include "minicraft/core/io/Localization.h"

namespace minicraft {

BooleanEntry::BooleanEntry(String label, bool initial)
	: ArrayEntry(label, true, arrayCast<Object*>(Array<Boolean> {Boolean(true), Boolean(false)})) {
	setSelection(initial ? 0 : 1);
}

String BooleanEntry::getLocalizationOption(Object* option) {
	return unbox<bool>(option) ? u"minicraft.display.entries.boolean.true"_s : u"minicraft.display.entries.boolean.false"_s;
}

String BooleanEntry::toString() {
	return Localization::getLocalized(getLabel(), Array<Object*>()) + u": "_s
		   + (unbox<Boolean>(getValue()) ? Localization::getLocalized(u"minicraft.display.entries.boolean.true"_s, Array<Object*>())
										 : Localization::getLocalized(u"minicraft.display.entries.boolean.false"_s, Array<Object*>()));
}

} // namespace minicraft
