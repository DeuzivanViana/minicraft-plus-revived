#include "platform/Resources.h"

#include <SDL3/SDL.h>

#include <cstring>

namespace platform {

static ByteStream* load(const std::string& path) {
	std::size_t size = 0;
	void* data = SDL_LoadFile(path.c_str(), &size);
	if (!data) return nullptr;
	Array<uint8_t> bytes(static_cast<int>(size));
	std::memcpy(bytes.data(), data, size);
	SDL_free(data);
	return new ByteStream(bytes);
}

ByteStream* ByteStream::open(Path* path) {
	ByteStream* stream = load(path->toString().toUtf8());
	if (!stream) throw new FileNotFoundException(path->toString());
	return stream;
}

ByteStream* ByteStream::open(Path* path, int maxSize) {
	SDL_PathInfo info;
	if (!SDL_GetPathInfo(path->toString().toUtf8().c_str(), &info)) throw new FileNotFoundException(path->toString());
	if (info.type != SDL_PATHTYPE_FILE) throw new IOException(path->toString() + u" is not a file"_s);
	if (info.size > static_cast<Uint64>(maxSize)) throw new IOException(path->toString() + u" is too large"_s);
	return open(path);
}

void ByteStream::replace(Path* path, Array<uint8_t> content) {
	String temporary = path->toString() + Files::TEMPORARY_EXTENSION;
	if (!SDL_SaveFile(temporary.toUtf8().c_str(), content.data(), static_cast<std::size_t>(content.length))) throw new IOException(String::fromUtf8(std::string(SDL_GetError())));
	Files::move(Path::get(temporary), path);
}

String ByteStream::readString() {
	return String::fromUtf8(reinterpret_cast<const char*>(bytes.data()), static_cast<std::size_t>(bytes.length)).replace(u"\r\n"_s, u"\n"_s);
}

Path* Resources::root() {
#ifdef SDL_PLATFORM_ANDROID
	return Path::get(String::fromUtf8(std::string(SDL_GetAndroidInternalStoragePath())) + u"/data"_s); // Unpacked by MinicraftActivity
#else
	const char* base = SDL_GetBasePath();
	return Path::get(String::fromUtf8(std::string(base ? base : "")) + u"data"_s);
#endif
}

ByteStream* Resources::open(const String& name) {
	return load(root()->resolve(name.startsWith(u"/"_s) ? name.substring(1) : name)->toString().toUtf8());
}

DirectoryWatcher::DirectoryWatcher(Path* folder) : folder(folder), known(nullptr), lastCheck(0) {
	if (!folder->toFile()->isDirectory()) throw new IOException(folder->toString());
	known = scan();
}

HashMap<String, String>* DirectoryWatcher::scan() {
	auto* files = new HashMap<String, String>();
	Array<String> names = folder->toFile()->list();
	if (names == nullptr) return files;
	for (const String& name : names) {
		SDL_PathInfo info;
		if (SDL_GetPathInfo(folder->resolve(name)->toString().toUtf8().c_str(), &info)) files->put(name, static_cast<int64_t>(info.modify_time) + u":"_s + static_cast<int64_t>(info.size));
	}
	lastCheck = System::currentTimeMillis();
	return files;
}

List<Path*>* DirectoryWatcher::poll() {
	auto* changes = new ArrayList<Path*>();
	if (System::currentTimeMillis() - lastCheck < 500) return changes;
	HashMap<String, String>* current = scan();
	for (auto* entry : *current->entrySet())
		if (!entry->getValue().equals(known->get(entry->getKey()))) changes->add(folder->resolve(entry->getKey()));
	for (const String& name : *known->keySet())
		if (!current->containsKey(name)) changes->add(folder->resolve(name));
	known = current;
	return changes;
}

} // namespace platform
