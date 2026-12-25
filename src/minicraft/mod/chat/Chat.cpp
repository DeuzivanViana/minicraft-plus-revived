#include "minicraft/mod/chat/Chat.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/JsonReader.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/multiplayer/Guest.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/multiplayer/Message.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

static constexpr int ANSWER_COLOR = 0xB4B4DC;
/** The names of the players have a color each. */
static constexpr int NAME_COLORS[] = {0xFFFF00, 0x78B4FF, 0xFF8C8C, 0x8CE68C};

static ChatCommand* running = nullptr;

static String localize(String key, String value) { return Localization::getLocalized(key, Array<Object*> {box(value)}); }

ChatCommand* ChatCommand::read(JsonReader* entry) {
	auto* command = new ChatCommand();
	command->name = entry->getText(u"name"_s, 16);
	if (!command->name.matches(u"^[a-z][a-z0-9]*$"_s)) throw new IOException(u"The name of a command can only have small letters and digits"_s);
	command->usage = entry->getText(u"usage"_s, 60, u""_s);
	command->help = entry->getText(u"help"_s, 100, u""_s);
	command->script = entry->getText(u"script"_s, 100);
	String who = entry->getText(u"who"_s, 20, u"everyone"_s);
	if (who.equals(u"operators"_s)) command->who = Who::Operators;
	else if (who.equals(u"host"_s)) command->who = Who::Host;
	else if (!who.equals(u"everyone"_s)) throw new IOException(u"\"who\" has to be everyone, operators or host"_s);
	command->isCheat = entry->getBoolean(u"cheat"_s, false);
	entry->finish();
	return command;
}

String ChatCommand::getHelp() { return mod->translate(help); }
String ChatCommand::getUsage() { return mod->translate(usage); }

String Chat::clean(String text) {
	auto* clean = new StringBuilder();
	for (char16_t c : text.toCharArray()) {
		const bool isControl = c < u' ' || (c >= 0x7F && c < 0xA0) || c == 0xAD || c == Color::COLOR_CHAR;
		const bool isInvisible = (c >= 0x200B && c <= 0x200F) || (c >= 0x2028 && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F) || c == 0xFEFF;
		const bool isHalf = c >= 0xD800 && c <= 0xDFFF; // The font has nothing like that.
		if (!isControl && !isInvisible && !isHalf) clean->append(c);
	}
	String line = clean->toString().trim();
	return line.length() > MAX_LENGTH ? line.substring(0, MAX_LENGTH).trim() : line;
}

String Chat::getName() {
	if (Guest* guest = Host::getCurrent()) return guest->getName();
	return Host::getHostName();
}

String Chat::getId() {
	if (Guest* guest = Host::getCurrent()) return guest->getId();
	return HOST_ID;
}

/** Finds out something about another player. */
static String readFrom(Player* player, String (*read)()) {
	String found = nullptr;
	Host::forEachPlayer([&] {
		if (Game::player == player) found = read();
	});
	return found;
}

bool Chat::mute(Player* other) {
	String id = readFrom(other, &Chat::getId);
	HashMap<String, String>* muted = PlayerInterface::current->muted;
	if (id == nullptr || other == Game::player || muted->size() >= PlayerInterface::MAX_MUTED) return false;
	muted->put(id, readFrom(other, &Chat::getName));
	return true;
}

bool Chat::unmute(String name) {
	HashMap<String, String>* muted = PlayerInterface::current->muted;
	for (auto* entry : *muted->entrySet()) {
		if (!entry->getValue().equalsIgnoreCase(name)) continue;
		muted->remove(entry->getKey());
		return true;
	}
	return false;
}

bool Chat::hasMuted(Player* other) {
	String id = readFrom(other, &Chat::getId);
	return id != nullptr && PlayerInterface::current->muted->containsKey(id);
}

static void add(String name, String text, int color) {
	auto* message = new ChatMessage();
	message->name = name;
	message->text = text;
	message->color = color;
	message->time = System::currentTimeMillis();
	ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
	messages->add(message);
	if (messages->size() > Chat::MAX_MESSAGES) messages->remove(0);
}

void Chat::tell(String text) {
	for (String line : text.split(u"\n"_s)) {
		if (line = clean(line); !line.isEmpty()) add(nullptr, line, ANSWER_COLOR);
	}
}

void Chat::say(String text) {
	String name = getName();
	const int color = NAME_COLORS[Host::getCurrentPlace() % static_cast<int>(std::size(NAME_COLORS))];
	Logging::NETWORK->info(u"<{}> {}"_s, Array<Object*> {box(name), box(text)});
	String id = getId();
	Host::forEachPlayer([&] {
		if (!PlayerInterface::current->muted->containsKey(id)) add(name, text, color);
	});
}

bool Chat::isTooFast() {
	const int64_t now = System::currentTimeMillis();
	ArrayList<Long>* times = PlayerInterface::current->messageTimes;
	while (!times->isEmpty() && now - static_cast<int64_t>(times->get(0)) > MILLISECONDS) times->remove(0);
	if (times->size() >= MESSAGES) return true;
	times->add(Long(now));
	return false;
}

void Chat::submit(String text) {
	text = clean(text);
	if (text.isEmpty()) return;
	if (isTooFast()) {
		ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
		String answer = localize(u"minicraft.chat.too_fast"_s, u""_s);
		if (messages->isEmpty() || !messages->get(messages->size() - 1)->text.equals(answer)) tell(answer);
		return;
	}
	if (text.startsWith(u"/"_s)) run(text.substring(1).trim());
	else say(text);
}

ArrayList<ChatCommand*>* Chat::getCommands() {
	auto* commands = new ArrayList<ChatCommand*>();
	auto* names = new HashSet<String>();
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (!mod->isLoaded() || mod->getScripts() == nullptr || mod->getScripts()->isStopped()) continue;
		for (ChatCommand* command : *mod->commands) {
			if (names->add(command->name)) commands->add(command);
		}
	}
	return commands;
}

ChatCommand* Chat::find(String name) {
	for (ChatCommand* command : *getCommands()) {
		if (command->name.equals(name)) return command;
	}
	return nullptr;
}

bool Chat::isAllowed(ChatCommand* command) {
	if (Host::getCurrent() == nullptr) return true;
	return command->who == ChatCommand::Who::Everyone || (command->who == ChatCommand::Who::Operators && PlayerInterface::current->isOperator);
}

bool Chat::isHostCommand() { return running != nullptr && Host::getCurrent() == nullptr; }

void Chat::run(String line) {
	if (running != nullptr) return tell(localize(u"minicraft.chat.failed"_s, line)); // A command cannot use others.
	Array<String> words = line.split(u" +"_s);
	String name = words.length == 0 ? u""_s : words[0].toLowerCase();
	ChatCommand* command = find(name);
	if (command == nullptr) return tell(localize(u"minicraft.chat.unknown"_s, name));
	if (!isAllowed(command)) return tell(localize(u"minicraft.chat.not_allowed"_s, name));
	if (command->isCheat && Game::isMode(u"minicraft.settings.mode.score"_s)) return tell(localize(u"minicraft.chat.no_cheats"_s, name));

	std::vector<script::Value> arguments;
	for (int i = 1; i < words.length; i++) arguments.emplace_back(words[i].toUtf8());
	const int space = line.indexOf(u" "_s);
	const std::string rest = space < 0 ? "" : line.substring(space + 1).trim().toUtf8();
	running = command;
	const script::Value answer = command->scripts->call(
		command->script, name.toUtf8().c_str(), {ModScripts::toValue(Game::player), script::Value::listOf(std::move(arguments)), rest});
	running = nullptr;
	if (command->scripts->isStopped()) return tell(localize(u"minicraft.chat.failed"_s, name));
	if (answer.kind == script::Value::Kind::Text) tell(String::fromUtf8(answer.text.substr(0, 4000)));
	else if (answer.kind == script::Value::Kind::Boolean && !answer.boolean) tell(localize(u"minicraft.chat.usage"_s, u"/"_s + name + (command->usage.isEmpty() ? u""_s : u" "_s + command->getUsage())));
}

} // namespace minicraft
