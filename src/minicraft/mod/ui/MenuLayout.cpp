#include "minicraft/mod/ui/MenuLayout.h"

#include "minicraft/gfx/Color.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/JsonReader.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"

namespace minicraft {

static constexpr int MAX_GROUPS = 20, MAX_ENTRIES = 50;

static JSONArray* readGroups(JSONObject* menus, String menu) { return (new JsonReader(menus))->getArray(menu, MAX_GROUPS); }

/** The key of the text of an entry, or null if it only shows something. */
static String keyOf(ListEntry* entry) {
	if (instanceOf<ArrayEntry>(entry)) return cast<ArrayEntry>(entry)->getLabel();
	if (instanceOf<SelectEntry>(entry)) return cast<SelectEntry>(entry)->getText();
	return nullptr;
}

/** Mods write only the end of a key, such as "achievements". */
static bool matches(ListEntry* entry, String name) {
	String key = keyOf(entry);
	return key != nullptr && (key.equals(name) || key.endsWith(u"."_s + name));
}

void MenuLayout::check(JSONObject* menus) {
	auto* reader = new JsonReader(menus);
	for (String menu : Array<String> {u"title"_s, u"pause"_s, u"options"_s}) {
		JSONArray* groups = reader->getArray(menu, MAX_GROUPS);
		for (int i = 0; i < groups->length(); i++) {
			auto* group = new JsonReader(groups->getJSONObject(i));
			group->getText(u"title"_s, 30, u""_s);
			JSONArray* names = group->getArray(u"entries"_s, MAX_ENTRIES);
			for (int j = 0; j < names->length(); j++) names->getString(j);
			group->finish();
		}
	}
	reader->finish();
}

List<ListEntry*>* MenuLayout::arrange(String menu, List<ListEntry*>* entries) {
	JSONArray* groups = nullptr;
	ContentMod* owner = nullptr;
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (mod->isLoaded() && mod->getMenus() != nullptr && mod->getMenus()->has(menu)) {
			groups = readGroups(mod->getMenus(), menu);
			owner = mod;
			break;
		}
	}
	if (groups == nullptr) return entries;

	auto* left = new ArrayList<ListEntry*>();
	for (ListEntry* entry : *entries) {
		if (keyOf(entry) != nullptr) left->add(entry);
	}
	auto* arranged = new ArrayList<ListEntry*>();
	auto addGroup = [&](String title, ArrayList<ListEntry*>* group) {
		if (group->isEmpty()) return;
		if (!arranged->isEmpty()) arranged->add(new BlankEntry());
		if (!title.isEmpty()) arranged->add(new StringEntry(title, Color::YELLOW, false));
		arranged->addAll(group);
	};
	for (int i = 0; i < groups->length(); i++) {
		auto* group = new JsonReader(groups->getJSONObject(i));
		JSONArray* names = group->getArray(u"entries"_s, MAX_ENTRIES);
		auto* found = new ArrayList<ListEntry*>();
		for (int j = 0; j < names->length(); j++) {
			for (int k = 0; k < left->size(); k++) {
				if (!matches(left->get(k), names->getString(j))) continue;
				found->add(left->remove(k));
				break;
			}
		}
		addGroup(owner->translate(group->getText(u"title"_s, 30, u""_s)), found);
	}
	addGroup(u""_s, left);
	return arranged;
}

} // namespace minicraft
