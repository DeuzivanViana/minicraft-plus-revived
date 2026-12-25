#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ContentMod;
class JsonReader;
class ModScripts;
class Player;

class ChatMessage : public Object {
public:
	String name; // Who wrote it, or null for an answer to a command
	String text;
	int color = -1;
	int64_t time = 0; // In milliseconds
};

/** A command of a mod, `/name`. Who may use it is checked here, and not by the script. */
class ChatCommand : public Object {
public:
	enum class Who { Everyone, Operators, Host };

	String name, usage, help, script;
	Who who = Who::Everyone;
	bool isCheat = false; // Is refused in the score mode
	ModScripts* scripts = nullptr;
	ContentMod* mod = nullptr;

	static ChatCommand* read(JsonReader* entry);
	/** In the language of the player, like the next one */
	String getHelp();
	String getUsage();
};

/**
 * What players write to each other and to the game. The messages stay on the device of the host, in the folder of the world (`WorldNotes`).
 * Everything here is for the current player, like the static fields of `Game`.
 */
class Chat {
	Chat();
	static void say(String text);
	static void run(String line);
	static bool isTooFast();

public:
	static constexpr int MAX_LENGTH = 200, MAX_MESSAGES = 100, MAX_COMMANDS = 100;
	/** So many messages are possible in this time. */
	static constexpr int MESSAGES = 5, MILLISECONDS = 5000;
	static constexpr String HOST_ID = u"host"_s;

	/** Sends a message to everybody, or runs a command if it starts with a slash. */
	static void submit(String text);
	/** Shows a line only to the current player. */
	static void tell(String text);
	/** Makes a text harmless: one line, without invisible characters, and not too long. */
	static String clean(String text);
	static String getName();
	/** Tells the current player from others in this world, also when it comes back. */
	static String getId();

	/** The current player does not want to read another one. Returns false if that is not possible. */
	static bool mute(Player* other);
	/** Takes that back, by the name, because the other one may be gone. */
	static bool unmute(String name);
	static bool hasMuted(Player* other);

	/** The command with this name of the first mod that has one, or null. */
	static ChatCommand* find(String name);
	static ArrayList<ChatCommand*>* getCommands();
	/** Whether the current player may use a command. */
	static bool isAllowed(ChatCommand* command);
	/** Whether the current command was written by the host, who alone decides about the others. */
	static bool isHostCommand();
};

} // namespace minicraft
