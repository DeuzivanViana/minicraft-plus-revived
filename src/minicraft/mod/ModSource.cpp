#include "minicraft/mod/ModSource.h"

namespace minicraft {

namespace {

class FolderSource : public ModSource {
	Path* folder;

public:
	explicit FolderSource(Path* folder) : folder(folder) {}
	bool has(String path) override { return Files::exists(folder->resolve(path)); }
	platform::ByteStream* read(String path, int maxSize) override {
		if (!has(path)) {
			throw new IOException(path + u" does not exist"_s);
		}
		return platform::ByteStream::open(folder->resolve(path), maxSize);
	}

protected:
	ArrayList<String>* listAll(String path) override {
		auto* names = new ArrayList<String>();
		File* file = folder->resolve(path)->toFile();
		if (file->isDirectory()) {
			for (String name : file->list()) names->add(name);
		}
		return names;
	}
};

class ArchiveSource : public ModSource {
	platform::ZipFile* archive;
	String prefix = u""_s; // Archives are often made of a folder instead of its content.

public:
	explicit ArchiveSource(platform::ZipFile* archive) : archive(archive) {
		if (archive->getEntry(u"mod.json"_s) != nullptr) {
			return;
		}
		for (platform::ZipEntry* entry : *archive->entries()) {
			String name = entry->getName();
			if (name.endsWith(u"/mod.json"_s) && name.indexOf(u"/"_s) == name.length() - 9) {
				prefix = name.substring(0, name.length() - 8);
				return;
			}
		}
	}
	bool has(String path) override { return archive->getEntry(prefix + path) != nullptr; }
	platform::ByteStream* read(String path, int maxSize) override {
		platform::ZipEntry* entry = archive->getEntry(prefix + path);
		if (entry == nullptr) {
			throw new IOException(path + u" does not exist"_s);
		}
		if (entry->getSize() > maxSize) {
			throw new IOException(path + u" is too large"_s);
		}
		return archive->getInputStream(entry);
	}

protected:
	ArrayList<String>* listAll(String path) override {
		auto* names = new ArrayList<String>();
		String start = prefix + path + u"/"_s;
		for (platform::ZipEntry* entry : *archive->entries()) {
			String name = entry->getName();
			if (name.startsWith(start) && name.indexOf(u"/"_s, start.length()) < 0) names->add(name.substring(start.length()));
		}
		return names;
	}
};

} // namespace

ArrayList<String>* ModSource::list(String folder, String ending) {
	auto* found = new ArrayList<String>();
	for (String name : *listAll(folder)) {
		if (name.endsWith(ending)) found->add(name.substring(0, name.length() - ending.length()));
	}
	found->sort(lambda<Comparator<String>>([](String a, String b) -> int { return a.compareTo(b); }));
	return found;
}

ModSource* ModSource::open(File* file) {
	if (file->isDirectory()) {
		return new FolderSource(file->toPath());
	}
	return open(platform::ByteStream::open(file->toPath(), MAX_ARCHIVE_SIZE), file->getName());
}

ModSource* ModSource::open(platform::ByteStream* archive, String name) {
	return new ArchiveSource(new platform::ZipFile(archive, name));
}

} // namespace minicraft
