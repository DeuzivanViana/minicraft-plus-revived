#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ClipboardHandler final : public Object {
public:
	/**
	 * Give the system clipboard data.
	 */
	void setClipboardContents(String string);

	/**
	 * Get the string from the system clipboard data.
	 * @return A string with the contents.
	 */
	String getClipboardContents();
};

} // namespace minicraft
