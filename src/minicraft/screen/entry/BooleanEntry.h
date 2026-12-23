#pragma once

#include "minicraft/screen/entry/ArrayEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class BooleanEntry : public ArrayEntry {
public:
	BooleanEntry(String label, bool initial);
	String getLocalizationOption(Object* option) override;
	String toString() override;
};

} // namespace minicraft
