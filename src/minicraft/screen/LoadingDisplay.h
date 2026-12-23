#pragma once

#include "minicraft/screen/Display.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Ellipsis;
class Screen;

class LoadingDisplay : public Display {
	static float percentage;
	static String progressType;
	static bool localizeProgressType;
	platform::Timer* t = nullptr;
	Ellipsis* ellipsis = nullptr;
	String msg = u""_s;

public:
	LoadingDisplay();
	void init(Display* parent) override;
	void onExit() override;
	static void setPercentage(float percent);
	static float getPercentage();
	static void setMessage(String progressType);
	static void setMessage(String progressType, bool localize);
	static void progress(float amt);
	void render(Screen* screen) override;
};

} // namespace minicraft
