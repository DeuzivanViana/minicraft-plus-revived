#pragma once

#include "platform/Resources.h"

namespace platform {

/** The dialog of the system in which the player chooses a file. The game goes on while it is open. */
class FileDialog {
public:
	/** What came out of the dialog. */
	class Result : public Object {
	public:
		ByteStream* file = nullptr; // Null if there was a problem
		String error;               // Null if there was none
	};

	/** Shows the dialog for files with this extension. Does nothing if it is already open. */
	static void show(const String& description, const String& extension);
	/** Returns the file that was chosen since the last call, or null. Files with more bytes than this are refused. */
	static Result* poll(int maxSize);
};

} // namespace platform
