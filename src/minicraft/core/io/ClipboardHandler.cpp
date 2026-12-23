#include "minicraft/core/io/ClipboardHandler.h"

#include "platform/Platform.h"

namespace minicraft {

void ClipboardHandler::setClipboardContents(String string) {
	platform::Desktop::setClipboard(string);
}

String ClipboardHandler::getClipboardContents() {
	return platform::Desktop::getClipboard();
}

} // namespace minicraft
