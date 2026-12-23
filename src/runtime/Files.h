#pragma once

#include "runtime/System.h"

namespace runtime {

class File;

/** A path of the file system. */
class Path : public Object {
	String value;

public:
	explicit Path(const String& path) : value(path) {}
	static Path* get(const String& first, const Array<String>& more = nullptr);

	Path* resolve(const String& other);
	Path* resolve(Path* other) { return resolve(other->toString()); }
	Path* relativize(Path* other);
	Path* getParent();
	Path* getFileName();
	Path* normalize();
	bool startsWith(Path* other);
	File* toFile();
	bool equals(Object* other) override;
	int hashCode() override { return toString().hashCode(); }
	String toString() override { return value; }
};

class File : public Object {
	String path;

public:
	explicit File(const String& path);
	File(const String& parent, const String& child) : File(parent + u"/"_s + child) {}
	File(File* parent, const String& child) : File(parent->path, child) {}

	bool exists();
	bool isDirectory();
	bool isLink();
	bool mkdir();
	bool mkdirs();
	bool remove();
	bool renameTo(File* target);
	Array<String> list();
	Array<File*> listFiles();
	template<class F> Array<File*> listFiles(F* filter);
	String getName();
	String getPath() { return path; }
	String getParent();
	Path* toPath() { return new Path(path); }
	bool equals(Object* other) override;
	String toString() override { return path; }
};

class Files {
public:
	/** Added to the name of a file while it is written. */
	static constexpr String TEMPORARY_EXTENSION = u".tmp"_s;

	static bool exists(Path* path) { return path->toFile()->exists(); }
	static bool isDirectory(Path* path) { return path->toFile()->isDirectory(); }
	static void copy(Path* from, Path* to);
	static void move(Path* from, Path* to);
	/** Replaces a file at once, so that a stopped write leaves the old one. */
	static void replace(const String& path, const String& content);
};

/** Reads a whole UTF-8 text file. */
String readTextFile(const String& path);

void writeTextFile(const String& path, const String& content);

class FileReader : public Object {
public:
	String text;

	explicit FileReader(const String& path) : text(readTextFile(path)) {}
};

class BufferedReader : public Object {
	String text;
	int position = 0;

public:
	explicit BufferedReader(FileReader* file) : text(file->text) {}
	String readLine();
	void close() {}
};

/** Writes a UTF-8 text file. The content reaches the disk when the writer is closed. */
class FileWriter : public Object {
	String path;
	StringBuilder* text;

public:
	explicit FileWriter(const String& path);
	void write(const String& content) { text->append(content); }
	void flush();
	void close() { flush(); }
};

class BufferedWriter : public Object {
	FileWriter* writer;

public:
	explicit BufferedWriter(FileWriter* writer) : writer(writer) {}
	void write(const String& content) { writer->write(content); }
	void flush() { writer->flush(); }
	void close() { writer->close(); }
};

class FilenameFilter : public Object {
public:
	virtual bool accept(File* directory, String name) = 0;
	template<class F, class Base = FilenameFilter> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		bool accept(File* directory, String name) override { return function(directory, name); }
	};
};

template<class F> Array<File*> File::listFiles(F* filter) {
	Array<String> names = list();
	if (names == nullptr) return nullptr;
	int count = 0;
	Array<File*> accepted(names.length);
	for (const String& name : names)
		if (filter->accept(this, name)) accepted[count++] = new File(this, name);
	Array<File*> result(count);
	for (int i = 0; i < count; i++) result[i] = accepted[i];
	return result;
}

} // namespace runtime
