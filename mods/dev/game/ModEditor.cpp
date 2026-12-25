#include "dev/game/ModEditor.h"

#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ContentName.h"
#include "platform/Image.h"
#include "runtime/Json.h"

namespace dev {

using namespace minicraft;

/** The folder of a mod, which has to be one of the known ones, so its name cannot lead anywhere else. */
static File* findMod(String mod) {
	if (!ModEditor::getMods()->contains(mod)) {
		throw new IOException(u"There is no mod in the folder \""_s + mod + u"\""_s);
	}
	return new File(ContentMods::getFolder(), mod);
}

static File* findFile(String mod, String path) {
	File* folder = findMod(mod);
	if (!path.matches(u"^([a-z-]+\\.json|lang/[a-z-]+\\.json|scripts/[a-z0-9][a-z0-9 -]*\\.luau)$"_s)) {
		throw new IOException(u"\""_s + path + u"\" is not a file for this. Use names like items.json, lang/pt-br.json or scripts/main.luau"_s);
	}
	return new File(folder, path);
}

static void makeFolderOf(File* file) {
	String path = file->getPath();
	(new File(path.substring(0, path.length() - file->getName().length() - 1)))->mkdirs();
}

ArrayList<String>* ModEditor::getMods() {
	auto* mods = new ArrayList<String>();
	File* folder = ContentMods::getFolder();
	if (!folder->isDirectory()) {
		return mods;
	}
	for (String name : folder->list()) {
		if ((new File(new File(folder, name), u"mod.json"_s))->exists()) {
			mods->add(name);
		}
	}
	mods->sort(lambda<Comparator<String>>([](String a, String b) -> int { return a.compareTo(b); }));
	return mods;
}

ArrayList<String>* ModEditor::getFiles(String mod) {
	ModSource* source = ModSource::open(findMod(mod));
	auto* files = new ArrayList<String>();
	files->add(u"mod.json"_s);
	for (String name : *source->list(u"."_s, u".json"_s)) {
		if (!name.equals(u"mod"_s)) files->add(name + u".json"_s);
	}
	for (String name : *source->list(u"scripts"_s, u".luau"_s)) files->add(u"scripts/"_s + name + u".luau"_s);
	for (String name : *source->list(u"lang"_s, u".json"_s)) files->add(u"lang/"_s + name + u".json"_s);
	return files;
}

String ModEditor::read(String mod, String path) {
	return platform::ByteStream::open(findFile(mod, path)->toPath(), MAX_FILE_SIZE)->readString();
}

void ModEditor::write(String mod, String path, String text) {
	File* file = findFile(mod, path);
	if (static_cast<int>(text.toUtf8().size()) > MAX_FILE_SIZE) {
		throw new IOException(path + u" is too large"_s);
	}
	if (path.endsWith(u".json"_s)) {
		try {
			if (text.trim().startsWith(u"["_s)) {
				new JSONArray(text);
			} else {
				new JSONObject(text);
			}
		} catch (Exception* e) {
			throw new IOException(path + u": "_s + e->getMessage());
		}
	}
	makeFolderOf(file);
	Files::replace(file->getPath(), text);
}

/** A text in JSON, with its quotation marks. */
static String quote(String text) {
	String list = (new JSONArray())->put(box(text))->toString();
	return list.substring(1, list.length() - 1);
}

void ModEditor::createMod(String id, String name) {
	if (id.length() > 32 || !id.matches(u"^[a-z0-9][a-z0-9-]*$"_s)) {
		throw new IOException(u"The id can only have small letters, digits and -"_s);
	}
	if (name.trim().isEmpty() || name.length() > 40) {
		throw new IOException(u"The name needs 1 to 40 letters"_s);
	}
	File* folder = new File(ContentMods::getFolder(), id);
	if (folder->exists()) {
		throw new IOException(u"The folder \""_s + id + u"\" exists already"_s);
	}
	folder->mkdirs();
	Files::replace((new File(folder, u"mod.json"_s))->getPath(), u"{\n\t\"api\": "_s + ContentMod::API_VERSION + u",\n\t\"id\": "_s + quote(id) + u",\n\t\"name\": "_s
		+ quote(name) + u",\n\t\"version\": \"1.0\"\n}\n"_s);
}

/** Puts an entry behind the others of a list, whose text stays as it is. Returns the new text of the file. */
static String append(String mod, String path, String name, String entry) {
	if (name.length() > 40 || !name.matches(u"^[a-z0-9][a-z0-9 -]*$"_s) || !name.trim().equals(name)) {
		throw new IOException(u"The name can only have small letters, digits, spaces and -"_s);
	}
	String text = findFile(mod, path)->exists() ? ModEditor::read(mod, path) : u"[]"_s;
	JSONArray* list = nullptr;
	try {
		list = new JSONArray(text);
		for (int i = 0; i < list->length(); i++) {
			if (list->getJSONObject(i)->optString(u"name"_s).equalsIgnoreCase(name)) {
				throw new IOException(u"The name \""_s + name + u"\" would be used twice"_s);
			}
		}
	} catch (Exception* e) {
		throw new IOException(path + u": "_s + e->getMessage());
	}
	const int end = text.lastIndexOf(u"]"_s);
	return text.substring(0, end).trim() + (list->length() == 0 ? u""_s : u","_s) + u"\n\t"_s + entry + u"\n]\n"_s;
}

/** An entry of a list, field by field */
class Entry {
	String text;

public:
	explicit Entry(const String& name, const String& title) : text(u"{ \"name\": "_s + quote(name)) {
		if (!title.isEmpty()) add(u"title"_s, title);
	}
	Entry& addRaw(const String& field, const String& value) {
		text = text + u", \""_s + field + u"\": "_s + value;
		return *this;
	}
	Entry& add(const String& field, const String& value) { return addRaw(field, quote(value)); }
	Entry& add(const String& field, int value) { return addRaw(field, u""_s + value); }
	Entry& add(const String& field, bool value) { return addRaw(field, value ? u"true"_s : u"false"_s); }
	String finish() { return text + u" }"_s; }
};

/** A color that is lighter or darker, and not transparent */
static int shade(int color, double factor) {
	int result = 0xFF;
	for (int shift : {16, 8, 0}) {
		result = result << 8 | Math::max(0, Math::min(255, toInt(((color >> shift) & 0xFF) * factor)));
	}
	return result;
}

static void writePicture(String mod, String folder, String name, platform::Image* image) {
	File* file = new File(findMod(mod), u"textures/"_s + folder + u"/"_s + name + u".png"_s);
	if (!file->exists()) {
		makeFolderOf(file);
		platform::ImageFile::writePng(image, file, true);
	}
}

/** A round thing with an outline and light from the upper left. */
static void drawBall(platform::Image* image, int left, int top, int size, int color) {
	const double middle = (size - 1) / 2.0, radius = size / 2.0;
	for (int y = 0; y < size; y++) {
		for (int x = 0; x < size; x++) {
			const double distance = Math::hypot(x - middle, y - middle);
			if (distance > radius) continue;
			const bool light = x + y < size * 0.7;
			image->fillRect(left + x, top + y, 1, 1, distance > radius - 1 ? shade(color, 0.35) : shade(color, light ? 1.35 : 1));
		}
	}
}

static platform::Image* drawItem(int color) {
	auto* image = new platform::Image(8, 8);
	drawBall(image, 0, 0, 8, color);
	return image;
}

static platform::Image* drawTile(int color) {
	auto* image = new platform::Image(16, 16);
	auto* random = new Random(color);
	for (int y = 0; y < 16; y++) {
		for (int x = 0; x < 16; x++) {
			image->fillRect(x, y, 1, 1, shade(color, 0.85 + random->nextInt(4) * 0.1));
		}
	}
	image->drawRect(0, 0, 15, 15, shade(color, 0.5));
	return image;
}

/** Front, back, and two steps to the right */
static platform::Image* drawCreature(int color, int size) {
	auto* image = new platform::Image(size * 4, size);
	const int unit = size / 16, body = size - 4 * unit;
	for (int frame = 0; frame < 4; frame++) {
		const int left = frame * size + 2 * unit;
		const int step = frame == 3 ? 2 * unit : 0;
		image->fillRect(left + 2 * unit + step, size - 4 * unit, 3 * unit, 4 * unit, shade(color, 0.5));
		image->fillRect(left + body - 5 * unit - step, size - 4 * unit, 3 * unit, 4 * unit, shade(color, 0.5));
		drawBall(image, left, unit, body, color);
		auto drawEye = [&](int x) {
			image->fillRect(left + x * unit, 5 * unit, 2 * unit, 3 * unit, static_cast<int>(0xFFFFFFFF));
			image->fillRect(left + x * unit, 6 * unit, unit, 2 * unit, static_cast<int>(0xFF101010));
		};
		if (frame == 0) {
			drawEye(3);
			drawEye(7);
		} else if (frame >= 2) {
			drawEye(8);
		}
	}
	return image;
}

void ModEditor::add(String mod, const ItemForm& form) {
	Entry entry(form.name, form.title);
	entry.add(u"type"_s, form.type);
	if (form.type.equals(u"food"_s)) {
		entry.add(u"feed"_s, form.feed);
	} else if (form.type.equals(u"armor"_s)) {
		entry.add(u"armor"_s, form.armor).add(u"level"_s, Math::max(1, form.level));
	} else if (form.type.equals(u"tool"_s)) {
		entry.add(u"tool"_s, form.tool).add(u"level"_s, Math::min(4, form.level)).add(u"attack"_s, form.attack);
	}
	String text = append(mod, u"items.json"_s, form.name, entry.finish());
	writePicture(mod, u"item"_s, form.name, drawItem(form.color));
	write(mod, u"items.json"_s, text);
}

void ModEditor::add(String mod, const TileForm& form) {
	Entry entry(form.name, form.title);
	entry.add(u"solid"_s, form.solid).add(u"light"_s, form.light).add(u"health"_s, form.health);
	if (!form.tool.isEmpty()) entry.add(u"tool"_s, form.tool);
	if (!form.behind.isEmpty()) entry.add(u"behind"_s, form.behind);
	String items;
	if (form.withItem) {
		entry.addRaw(u"drops"_s, u"[{ \"item\": "_s + quote(form.name) + u" }]"_s);
		Entry item(form.name, form.title);
		item.add(u"type"_s, u"tile"_s).add(u"tile"_s, form.name).addRaw(u"on"_s, u"[\"grass\", \"dirt\", \"sand\"]"_s);
		items = append(mod, u"items.json"_s, form.name, item.finish());
	}
	String tiles = append(mod, u"tiles.json"_s, form.name, entry.finish());
	writePicture(mod, u"tile"_s, form.name, drawTile(form.color));
	if (form.withItem) {
		writePicture(mod, u"item"_s, form.name, drawItem(form.color));
		write(mod, u"items.json"_s, items);
	}
	write(mod, u"tiles.json"_s, tiles);
}

void ModEditor::add(String mod, const CreatureForm& form) {
	Entry entry(form.name, form.title);
	entry.add(u"health"_s, form.health).add(u"size"_s, form.size).add(u"speed"_s, form.speed).add(u"touch damage"_s, form.touchDamage);
	if (form.boss) entry.add(u"boss"_s, true);
	if (!form.drop.isEmpty()) entry.addRaw(u"drops"_s, u"[{ \"item\": "_s + quote(form.drop) + u", \"min\": 1, \"max\": 2 }]"_s);
	auto* levels = new JSONArray();
	if (form.sky) levels->put(box(u"sky"_s));
	if (form.surface) levels->put(box(u"surface"_s));
	if (form.caves) levels->put(box(u"caves"_s));
	if (form.dungeon) levels->put(box(u"dungeon"_s));
	if (levels->length() > 0 && !form.boss) { // Bosses are only created by scripts.
		entry.addRaw(u"spawn"_s, u"{ \"levels\": "_s + levels->toString() + u", \"chance\": "_s + form.chance + u" }"_s);
	}
	if (form.withScript) entry.add(u"script"_s, form.name);
	String text = append(mod, u"creatures.json"_s, form.name, entry.finish());
	writePicture(mod, u"creature"_s, form.name, drawCreature(form.color, form.size));
	String script = u"scripts/"_s + form.name + u".luau"_s;
	if (form.withScript && !findFile(mod, script)->exists()) {
		write(mod, script, u"-- Runs 60 times per second for each of these creatures.\nfunction tick(self)\n\tlocal player = self:nearestPlayer()\n"
			u"\tif player and self:distanceTo(player) < 100 then\n\t\tself:moveTowards(player)\n\telse\n\t\tself:stop()\n\tend\nend\n"_s);
	}
	write(mod, u"creatures.json"_s, text);
}

} // namespace dev
