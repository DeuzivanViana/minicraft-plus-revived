#include "platform/ZipFile.h"

#include "stb_image.h"

namespace platform {

static constexpr int END_SIGNATURE = 0x06054B50, ENTRY_SIGNATURE = 0x02014B50, LOCAL_SIGNATURE = 0x04034B50;
/** The largest file that is read, in bytes. A few compressed bytes can become a file that fills the memory. */
static constexpr int MAX_SIZE = 64 << 20;

int ZipFile::readShort(int position) { return bytes[position] | bytes[position + 1] << 8; }
int ZipFile::readInt(int position) { return static_cast<int>(static_cast<unsigned>(readShort(position)) | static_cast<unsigned>(readShort(position + 2)) << 16); }

ZipFile::ZipFile(File* file) : ZipFile(ByteStream::open(file->toPath()), file->getPath()) {}

ZipFile::ZipFile(ByteStream* archive, const String& name) : bytes(archive->bytes) {
	try {
		int end = bytes.length - 22;
		while (end >= 0 && readInt(end) != END_SIGNATURE) end--;
		if (end < 0) throw new IOException(name + u" is not a zip file"_s);
		int position = readInt(end + 16);
		for (int left = readShort(end + 10); left > 0; left--) {
			if (readInt(position) != ENTRY_SIGNATURE) throw new IOException(name + u" is damaged"_s);
			auto* entry = new ZipEntry();
			entry->method = readShort(position + 10);
			entry->compressedSize = readInt(position + 20);
			entry->size = readInt(position + 24);
			entry->offset = readInt(position + 42);
			int nameLength = readShort(position + 28);
			if (nameLength > 0) entry->name = String::fromUtf8(reinterpret_cast<const char*>(&bytes[position + 46]), static_cast<std::size_t>(Math::min(nameLength, bytes.length - position - 46)));
			else entry->name = u""_s;
			index->put(entry->name, entry);
			position += 46 + nameLength + readShort(position + 30) + readShort(position + 32);
		}
	} catch (IndexOutOfBoundsException*) {
		throw new IOException(name + u" is damaged"_s);
	}
}

List<ZipEntry*>* ZipFile::entries() { return new ArrayList<ZipEntry*>(static_cast<Iterable<ZipEntry*>*>(index->values())); }

ByteStream* ZipFile::getInputStream(ZipEntry* entry) {
	try {
		if (readInt(entry->offset) != LOCAL_SIGNATURE || entry->size < 0 || entry->compressedSize < 0) throw new IOException(entry->name + u" is damaged"_s);
		if (entry->size > MAX_SIZE) throw new IOException(entry->name + u" is too large"_s);
		int start = entry->offset + 30 + readShort(entry->offset + 26) + readShort(entry->offset + 28);
		if (start > bytes.length - entry->compressedSize) throw new IOException(entry->name + u" is damaged"_s);
		if (entry->method == 0) return new ByteStream(Arrays::copyOfRange(bytes, start, start + entry->compressedSize));
		if (entry->method != 8) throw new IOException(entry->name + u" uses an unsupported compression"_s);
		Array<uint8_t> result(entry->size);
		if (entry->size == 0) return new ByteStream(result);
		int written = stbi_zlib_decode_noheader_buffer(reinterpret_cast<char*>(result.data()), result.length, reinterpret_cast<const char*>(bytes.data() + start), entry->compressedSize);
		if (written != entry->size) throw new IOException(entry->name + u" is damaged"_s);
		return new ByteStream(result);
	} catch (IndexOutOfBoundsException*) {
		throw new IOException(entry->name + u" is damaged"_s);
	}
}

} // namespace platform
