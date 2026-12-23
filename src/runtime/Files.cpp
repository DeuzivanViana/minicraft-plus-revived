#include "runtime/Runtime.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace runtime {

namespace fs = std::filesystem;

static fs::path native(const String& path) {
	if (path.isNull()) throwNullPointer();
	return fs::path(std::u16string(path.data(), static_cast<std::size_t>(path.length())));
}
static String text(const fs::path& path) {
	std::u16string value = path.generic_u16string();
	return String::copyOf(value.data(), static_cast<int>(value.size()));
}
/** Removes repeated and trailing separators. */
static String clean(const String& path) {
	auto* result = new StringBuilder();
	for (int i = 0; i < path.length(); i++) {
		char16_t c = path.charAt(i);
#ifdef _WIN32
		if (c == u'\\') c = u'/';
#endif
		if (c == u'/' && result->length() > 0 && result->charAt(result->length() - 1) == u'/') continue;
		result->append(str(c));
	}
	if (result->length() > 1 && result->charAt(result->length() - 1) == u'/') result->deleteCharAt(result->length() - 1);
	return result->toString();
}

// Paths

Path* Path::get(const String& first, const Array<String>& more) {
	String path = first;
	for (const String& part : more) path += u"/"_s + part;
	return new Path(clean(path));
}
Path* Path::resolve(const String& other) {
	if (other.isEmpty()) return this;
	if (value.isEmpty() || native(other).is_absolute()) return new Path(clean(other));
	return new Path(clean(value + u"/"_s + other));
}
Path* Path::relativize(Path* other) { return new Path(text(native(other->value).lexically_relative(native(value)))); }
Path* Path::getParent() {
	fs::path path = native(value);
	return path.has_parent_path() ? new Path(text(path.parent_path())) : nullptr;
}
Path* Path::getFileName() { return new Path(text(native(value).filename())); }
Path* Path::normalize() { return new Path(clean(text(native(value).lexically_normal()))); }
bool Path::startsWith(Path* other) { return value.equals(other->value) || value.startsWith(other->value + u"/"_s); }
File* Path::toFile() { return new File(value); }
bool Path::equals(Object* other) {
	auto* path = dynamic_cast<Path*>(other);
	return path && path->value.equals(value);
}

// Files

File::File(const String& path) : path(clean(path)) {}
bool File::exists() {
	std::error_code error;
	return fs::exists(native(path), error);
}
bool File::isDirectory() {
	std::error_code error;
	return fs::is_directory(native(path), error);
}
bool File::isLink() {
	std::error_code error;
	return fs::is_symlink(native(path), error);
}
bool File::mkdir() {
	std::error_code error;
	return fs::create_directory(native(path), error);
}
bool File::mkdirs() {
	std::error_code error;
	return fs::create_directories(native(path), error);
}
bool File::remove() {
	std::error_code error;
	return fs::remove(native(path), error);
}
bool File::renameTo(File* target) {
	std::error_code error;
	fs::rename(native(path), native(target->path), error);
	return !error;
}
Array<String> File::list() {
	std::error_code error;
	fs::directory_iterator iterator(native(path), error);
	if (error) return nullptr;
	auto* names = new ArrayList<String>();
	for (const auto& entry : iterator) names->add(text(entry.path().filename()));
	return names->toArray();
}
Array<File*> File::listFiles() {
	Array<String> names = list();
	if (names == nullptr) return nullptr;
	Array<File*> files(names.length);
	for (int i = 0; i < names.length; i++) files[i] = new File(this, names[i]);
	return files;
}
String File::getName() { return text(native(path).filename()); }
String File::getParent() {
	fs::path file = native(path);
	return file.has_parent_path() ? text(file.parent_path()) : String();
}
bool File::equals(Object* other) {
	auto* file = dynamic_cast<File*>(other);
	return file && file->path.equals(path);
}

static void check(const std::error_code& error, Path* path) {
	if (error) throw new IOException(path->toString() + u": "_s + String::fromUtf8(error.message()));
}
void Files::copy(Path* from, Path* to) {
	std::error_code error;
	if (isDirectory(from)) fs::create_directory(native(to->toString()), error);
	else fs::copy_file(native(from->toString()), native(to->toString()), error);
	check(error, to);
}
void Files::move(Path* from, Path* to) {
	std::error_code error;
	fs::rename(native(from->toString()), native(to->toString()), error);
	check(error, from);
}

void Files::replace(const String& path, const String& content) {
	String temporary = path + TEMPORARY_EXTENSION;
	writeTextFile(temporary, content);
	move(Path::get(temporary), Path::get(path));
}

// Text

String readTextFile(const String& path) {
	std::ifstream file(native(path), std::ios::binary);
	if (!file || (new File(path))->isDirectory()) throw new FileNotFoundException(path + u" (No such file or directory)"_s);
	std::ostringstream content;
	content << file.rdbuf();
	return String::fromUtf8(content.str());
}
String BufferedReader::readLine() {
	if (position >= text.length()) return nullptr;
	int begin = position;
	while (position < text.length() && text.charAt(position) != u'\n' && text.charAt(position) != u'\r') position++;
	String line = text.substring(begin, position);
	if (position + 1 < text.length() && text.charAt(position) == u'\r' && text.charAt(position + 1) == u'\n') position++;
	position++;
	return line;
}

FileWriter::FileWriter(const String& path) : path(path), text(new StringBuilder()) { flush(); }
void FileWriter::flush() { writeTextFile(path, text->toString()); }
void writeTextFile(const String& path, const String& content) {
	std::ofstream file(native(path), std::ios::binary | std::ios::trunc);
	std::string bytes = content.toUtf8();
	file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
	file.flush();
	if (!file) throw new IOException(path + u" (could not be written)"_s);
}

} // namespace runtime
