#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

/**
 * @deprecated This class is not used as this is replaced by an anonymous class in `TitleDisplay`.
 */
class PlayDisplay : public Display {
public:
	PlayDisplay();
};

} // namespace minicraft
