#pragma once

#include "runtime/Runtime.h"

namespace platform {

using namespace runtime;

/** The whole content of a file. */
class ByteStream : public Object {
public:
	Array<uint8_t> bytes;

	explicit ByteStream(Array<uint8_t> bytes) : bytes(bytes) {}
	/** Reads a file, or throws an exception if it can not be read. */
	static ByteStream* open(Path* path);
	/** Reads a file that is not trusted: it has to be a regular file of at most this many bytes. */
	static ByteStream* open(Path* path, int maxSize);
	/** Writes a file, so that a stopped write leaves the old one. */
	static void replace(Path* path, Array<uint8_t> content);
	/** Decodes the content as UTF-8 text, with unified line ends. */
	String readString();
};

/** The files that are shipped together with the game, inside the `data` folder. */
class Resources {
public:
	/** The folder of the files. */
	static Path* root();
	/** Opens a file by its name, such as `/resources/logo.png`. It returns null if there is no such file. */
	static ByteStream* open(const String& name);
};

/** Detects changes of the files of a folder. */
class DirectoryWatcher : public Object {
	Path* folder;
	HashMap<String, String>* known;
	int64_t lastCheck;

	HashMap<String, String>* scan();

public:
	explicit DirectoryWatcher(Path* folder);
	/** Returns the files that were created, changed or deleted since the last call. */
	List<Path*>* poll();
};

} // namespace platform
