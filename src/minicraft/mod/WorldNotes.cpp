#include "minicraft/mod/WorldNotes.h"

#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Message.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/util/Logging.h"
#include "platform/Resources.h"

namespace minicraft {

/** By the ids of the players */
static HashMap<String, JSONObject*>* players = nullptr;
/** What mods remember, by their ids. Also of mods that are not installed now. */
static HashMap<String, JSONObject*>* values = nullptr;
static bool hasFile = false;

static File* getFile(String folder) { return new File(folder, u"mods.json"_s); }

void WorldNotes::open(String folder) {
	players = new HashMap<String, JSONObject*>();
	values = new HashMap<String, JSONObject*>();
	hasFile = folder != nullptr && getFile(folder)->exists();
	if (!hasFile) return;
	try {
		auto* all = new JSONObject(platform::ByteStream::open(getFile(folder)->toPath(), MAX_SIZE)->readString());
		if (JSONObject* mods = all->optJSONObject(u"mods"_s)) {
			for (String id : *mods->keySet()) values->put(id, mods->getJSONObject(id));
		}
		JSONObject* saved = all->getJSONObject(u"players"_s);
		for (String id : *saved->keySet()) {
			if (players->size() < MAX_PLAYERS) players->put(id, saved->getJSONObject(id));
		}
	} catch (Exception* e) { // The world is more important than its chat.
		Logging::SAVELOAD->warn(u"mods.json of the world is damaged: {}"_s, Array<Object*> {box(e->getMessage())});
	}
	restore(Chat::HOST_ID);
}

/** Returns null if there is nothing to remember about the current player. */
JSONObject* WorldNotes::describe() {
	PlayerInterface* current = PlayerInterface::current;
	auto* notes = new JSONObject();
	auto* messages = new JSONArray();
	for (ChatMessage* message : *current->messages) {
		if (message->name == nullptr) continue; // Answers to commands and private messages are not kept.
		auto* entry = new JSONObject();
		entry->put(u"name"_s, box(message->name));
		entry->put(u"text"_s, box(message->text));
		entry->put(u"color"_s, message->color);
		entry->put(u"time"_s, box(static_cast<double>(message->time)));
		messages->put(entry);
	}
	while (messages->length() > MAX_MESSAGES) messages->toList()->remove(0);
	if (messages->length() > 0) notes->put(u"chat"_s, static_cast<Object*>(messages));
	if (current->isOperator) notes->put(u"operator"_s, true);
	if (!current->muted->isEmpty()) {
		auto* muted = new JSONObject();
		for (auto* entry : *current->muted->entrySet()) muted->put(entry->getKey(), box(entry->getValue()));
		notes->put(u"muted"_s, muted);
	}
	if (notes->isEmpty()) return nullptr;
	notes->put(u"seen"_s, box(static_cast<double>(System::currentTimeMillis())));
	return notes;
}

void WorldNotes::keep(String id) {
	if (players == nullptr) return;
	JSONObject* notes = describe();
	players->remove(id);
	if (notes == nullptr) return;
	while (players->size() >= MAX_PLAYERS) {
		String oldest = nullptr;
		double time = HUGE_VAL;
		for (auto* entry : *players->entrySet()) {
			Object* seen = entry->getValue()->opt(u"seen"_s);
			const double found = isBoxed<double>(seen) ? unbox<double>(seen) : 0;
			if (!entry->getKey().equals(Chat::HOST_ID) && found < time) {
				oldest = entry->getKey();
				time = found;
			}
		}
		if (oldest == nullptr) return;
		players->remove(oldest);
	}
	players->put(id, notes);
}

void WorldNotes::restore(String id) {
	JSONObject* notes = players == nullptr ? nullptr : players->get(id);
	if (notes == nullptr) return;
	PlayerInterface* current = PlayerInterface::current;
	try {
		JSONArray* messages = notes->optJSONArray(u"chat"_s);
		for (int i = messages == nullptr ? 0 : Math::max(0, messages->length() - MAX_MESSAGES); messages != nullptr && i < messages->length(); i++) {
			JSONObject* entry = messages->getJSONObject(i);
			auto* message = new ChatMessage();
			message->name = Chat::clean(entry->getString(u"name"_s));
			if (message->name.length() > protocol::MAX_NAME) message->name = message->name.substring(0, protocol::MAX_NAME);
			message->text = Chat::clean(entry->getString(u"text"_s));
			message->color = entry->getInt(u"color"_s) & 0xFFFFFF;
			const double now = static_cast<double>(System::currentTimeMillis()), time = entry->getDouble(u"time"_s);
			message->time = static_cast<int64_t>(time >= 0 && time <= now ? time : 0);
			if (!message->text.isEmpty()) current->messages->add(message);
		}
		current->isOperator = notes->optBoolean(u"operator"_s);
		if (JSONObject* muted = notes->optJSONObject(u"muted"_s)) {
			for (String other : *muted->keySet()) {
				if (current->muted->size() < PlayerInterface::MAX_MUTED) current->muted->put(other, Chat::clean(muted->getString(other)));
			}
		}
	} catch (Exception* e) {
		Logging::SAVELOAD->warn(u"mods.json of the world is damaged: {}"_s, Array<Object*> {box(e->getMessage())});
	}
}

Object* WorldNotes::getValue(String mod, String key) {
	JSONObject* found = values == nullptr ? nullptr : values->get(mod);
	Object* value = found == nullptr ? nullptr : found->opt(key);
	if (value == nullptr || isBoxed<bool>(value) || isBoxed<String>(value)) return value;
	try {
		return box(found->getDouble(key)); // A file has whole numbers too.
	} catch (Exception*) { // Somebody changed the file.
		return nullptr;
	}
}

void WorldNotes::setValue(String mod, String key, Object* value) {
	if (values == nullptr) return;
	auto* changed = new JSONObject(); // A copy, so that nothing changes if it is too much
	if (JSONObject* before = values->get(mod)) {
		for (String other : *before->keySet()) {
			if (!other.equals(key)) changed->put(other, before->opt(other));
		}
	}
	if (value != nullptr) changed->put(key, value);
	if (static_cast<int>(changed->keySet()->size()) > MAX_VALUES || changed->toString().toUtf8().size() > MAX_VALUES_SIZE) {
		throw new IllegalArgumentException(u"world.set can only keep "_s + MAX_VALUES + u" values and "_s + MAX_VALUES_SIZE + u" bytes"_s);
	}
	values->put(mod, changed);
}

void WorldNotes::write(String folder, SaveBatch* batch) {
	if (players == nullptr) return;
	keep(Chat::HOST_ID);
	if (players->isEmpty() && values->isEmpty() && !hasFile) return;
	hasFile = true;
	auto* saved = new JSONObject();
	for (auto* entry : *players->entrySet()) saved->put(entry->getKey(), entry->getValue());
	auto* all = new JSONObject();
	all->put(u"players"_s, saved);
	auto* mods = new JSONObject();
	for (auto* entry : *values->entrySet()) mods->put(entry->getKey(), entry->getValue());
	all->put(u"mods"_s, mods);
	batch->add(getFile(folder)->getPath(), all->toString());
}

} // namespace minicraft
