#pragma once

#include "runtime/Runtime.h"

namespace platform {

using namespace runtime;

/** Services of the desktop environment. */
class Desktop {
public:
	/** Whether links can be opened. */
	static bool canBrowse() { return true; }
	/** Opens a link in the browser. */
	static void browse(const String& url);
	static void setClipboard(const String& text);
	static String getClipboard();
};

class MessageDialog {
public:
	static constexpr int WARNING = 0, INFORMATION = 1, ERROR = 2;

	/**
	 * Shows a message and waits for the answer.
	 * @param defaultButton The index of the button that is selected at first
	 * @return The index of the chosen button, or -1 if the dialog was closed
	 */
	static int show(int icon, const String& title, const String& message, Array<String> buttons, int defaultButton);
};

} // namespace platform
