#pragma once

#include "platform/Resources.h"

namespace platform {

class ZipEntry : public Object {
	friend class ZipFile;
	String name;
	int offset = 0, compressedSize = 0, size = 0, method = 0;

public:
	String getName() { return name; }
	/** The size when it is not compressed. */
	int getSize() { return size; }
	bool isDirectory() { return name.endsWith(u"/"_s); }
};

/** Reads the files of a zip archive, such as a resource pack. */
class ZipFile : public Object {
	Array<uint8_t> bytes;
	LinkedHashMap<String, ZipEntry*>* index = new LinkedHashMap<String, ZipEntry*>();

	int readShort(int position);
	int readInt(int position);

public:
	explicit ZipFile(File* file);
	/** Reads an archive that is already in the memory. The name is only used in messages. */
	ZipFile(ByteStream* archive, const String& name);
	List<ZipEntry*>* entries();
	/** Finds a file by its path, or returns null. */
	ZipEntry* getEntry(const String& name) { return index->get(name); }
	ByteStream* getInputStream(ZipEntry* entry);
	void close() {}
};

} // namespace platform
