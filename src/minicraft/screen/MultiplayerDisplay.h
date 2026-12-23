#pragma once

#include "minicraft/screen/Display.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class Ellipsis;
class InputHandler;
class Screen;

//import minicraft.network.Analytics;

/**
 * @deprecated As multiplayer mode removed. This class is not localized.
 */
class MultiplayerDisplay : public Display {
public:
	class State;

private:
	static constexpr String domain = u"https://playminicraft.com"_s;

public:
	static String savedIP;
	static String savedUUID;
	static String savedUsername;

private:
	String email = u""_s;
	String waitingMessage = u"waiting..."_s;
	String loadingMessage = u"nothing"_s;
	String errorMessage = u""_s;
	String typing;
	bool inputIsValid = false;
	bool online = false;
	bool typingEmail = true;
	Ellipsis* ellipsis = nullptr;

public:
	class State : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_WAITING,
			ORD_LOGIN,
			ORD_ENTERIP,
			ORD_LOADING,
			ORD_ERROR,
		};

		static State* WAITING;
		static State* LOGIN;
		static State* ENTERIP;
		static State* LOADING;
		static State* ERROR;

		static Array<State*> values();
		static State* valueOf(String name);

		State(String enumName, int enumOrdinal);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

private:
	MultiplayerDisplay::State* curState = nullptr;

public:
	MultiplayerDisplay();
	explicit MultiplayerDisplay(bool pingSite);

private:
	void contactAccountServer(Action* sitePingCallback);
	void onSiteResponded(Action* sitePingCallback);
	void onSiteUnreachable(Action* sitePingCallback);

public:
	void tick(InputHandler* input) override;
	void setWaitMessage(String message);
	void setLoadingMessage(String msg);
	void setError(String msg);

private:
	void setError(String msg, bool overrideMenu);

public:
	void render(Screen* screen) override;
};

} // namespace minicraft
