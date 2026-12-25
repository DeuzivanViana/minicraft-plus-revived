#pragma once

#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ui/ModUi.h"

namespace minicraft {

/** What the interfaces of mods keep for each player. `Guest::exchange` changes the current one. */
class PlayerInterface : public Object {
public:
	static PlayerInterface* current;
	static constexpr int MAX_MUTED = 100;

	ModUi* hud = nullptr; // What a mod adds to the status display, or null
	UiMemory* hudMemory = new UiMemory();
	bool hudTapped = false;
	int hudTapX = 0, hudTapY = 0;
	int hudWidth = 288; // Of the last picture

	ArrayList<ChatMessage*>* messages = new ArrayList<ChatMessage*>();
	ArrayList<Long>* messageTimes = new ArrayList<Long>(); // Of the last ones that this player wrote
	HashMap<String, String>* muted = new HashMap<String, String>(); // Whom this player does not read: ids and names
	bool isOperator = false; // Whether the host allowed this guest to use the commands of operators
};

} // namespace minicraft
