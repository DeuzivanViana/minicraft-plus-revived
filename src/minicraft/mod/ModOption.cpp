#include "minicraft/mod/ModOption.h"

#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/JsonReader.h"
#include "minicraft/util/Logging.h"
#include "platform/Resources.h"

namespace minicraft {

static File* getFile() { return new File(ContentMods::getFolder(), u"options.json"_s); }

/** What was chosen for all mods, by their ids */
static JSONObject* readAll() {
	if (!getFile()->exists()) return new JSONObject();
	try {
		return new JSONObject(platform::ByteStream::open(getFile()->toPath(), ContentMod::MAX_JSON_SIZE)->readString());
	} catch (Exception* e) {
		Logging::GAMEHANDLER->warn(u"The options of the mods are damaged: {}"_s, Array<Object*> {box(e->getMessage())});
		return new JSONObject();
	}
}

static int indexOf(const Array<String>& choices, const String& choice) {
	for (int i = 0; i < choices.length; i++) {
		if (choices[i].equals(choice)) return i;
	}
	return -1;
}

ModOption* ModOption::read(JsonReader* entry) {
	auto* option = new ModOption();
	option->name = entry->getText(u"name"_s, 20);
	if (!option->name.matches(u"^[a-z0-9][a-z0-9-]*$"_s)) throw new IOException(u"The name of an option can only have small letters, digits and -"_s);
	option->title = entry->getText(u"title"_s, 24);
	String type = entry->getText(u"type"_s, 20);
	if (type.equals(u"toggle"_s)) {
		option->fallback = entry->getBoolean(u"default"_s, false) ? 1 : 0;
	} else if (type.equals(u"number"_s)) {
		option->type = Type::Number;
		option->min = entry->getInt(u"min"_s, -1'000'000, 1'000'000);
		option->max = entry->getInt(u"max"_s, option->min, 1'000'000);
		if (option->max - option->min >= MAX_VALUES) throw new IOException(u"An option can have up to "_s + MAX_VALUES + u" values"_s);
		option->fallback = entry->getInt(u"default"_s, option->min, option->max, option->min);
	} else if (type.equals(u"choice"_s)) {
		option->type = Type::Choice;
		JSONArray* choices = entry->getArray(u"choices"_s, 20);
		if (choices->length() == 0) throw new IOException(u"\"choices\" has to be a list of texts"_s);
		option->choices = newArray<String>(choices->length());
		for (int i = 0; i < choices->length(); i++) {
			option->choices[i] = choices->getString(i);
			if (option->choices[i].isEmpty() || option->choices[i].length() > 16) throw new IOException(u"\"choices\" can have up to 16 letters each"_s);
		}
		option->max = choices->length() - 1;
		option->fallback = indexOf(option->choices, entry->getText(u"default"_s, 16, option->choices[0]));
		if (option->fallback < 0) throw new IOException(u"\"default\" has to be one of the \"choices\""_s);
	} else {
		throw new IOException(u"\"type\" has to be toggle, number or choice"_s);
	}
	entry->finish();
	option->value = option->fallback;
	return option;
}

void ModOption::set(int newValue) {
	if (newValue >= min && newValue <= max) value = newValue;
}

void ModOption::load(ContentMod* mod) {
	JSONObject* values = mod->options->isEmpty() ? nullptr : readAll()->optJSONObject(mod->id);
	if (values == nullptr) return;
	for (ModOption* option : *mod->options) {
		Object* saved = values->opt(option->name);
		if (option->type == Type::Toggle && isBoxed<bool>(saved)) option->set(unbox<bool>(saved) ? 1 : 0);
		else if (option->type == Type::Number && isBoxed<Integer>(saved)) option->set(unbox<Integer>(saved));
		else if (option->type == Type::Choice && isBoxed<String>(saved)) option->set(indexOf(option->choices, unbox<String>(saved)));
	}
}

void ModOption::save(ContentMod* mod) {
	JSONObject* all = readAll();
	auto* values = new JSONObject();
	for (ModOption* option : *mod->options) {
		switch (option->type) {
			case Type::Toggle: values->put(option->name, option->value == 1); break;
			case Type::Number: values->put(option->name, option->value); break;
			case Type::Choice: values->put(option->name, box(option->choices[option->value])); break;
		}
	}
	all->put(mod->id, values);
	Files::replace(getFile()->getPath(), all->toString());
}

} // namespace minicraft
