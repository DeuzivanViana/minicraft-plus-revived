#pragma once

#include "platform/ZipFile.h"

namespace minicraft {

/**
 * The files of a mod, in a folder or in an archive, which is read without unpacking it.
 * Mods are not trusted: callers only ask for fixed paths or for paths made of checked names, and give the largest size they accept.
 */
class ModSource : public Object {
public:
	static constexpr int MAX_ARCHIVE_SIZE = 32 << 20;

	/** Opens a folder or an archive. Throws an `IOException` if that is not possible. */
	static ModSource* open(File* file);
	static ModSource* open(platform::ByteStream* archive, String name);

	virtual bool has(String path) = 0;
	/** Reads a file, or throws an `IOException`. */
	virtual platform::ByteStream* read(String path, int maxSize) = 0;
};

} // namespace minicraft
