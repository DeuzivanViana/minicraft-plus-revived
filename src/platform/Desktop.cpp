#include "platform/Desktop.h"

#include <SDL3/SDL.h>

#include <vector>

namespace platform {

void Desktop::browse(const String& url) {
	if (!SDL_OpenURL(url.toUtf8().c_str())) throw new IOException(String::fromUtf8(std::string(SDL_GetError())));
}
void Desktop::setClipboard(const String& text) { SDL_SetClipboardText(text.toUtf8().c_str()); }
String Desktop::getClipboard() {
	char* text = SDL_GetClipboardText();
	String result = String::fromUtf8(std::string(text ? text : ""));
	SDL_free(text);
	return result;
}

int MessageDialog::show(int icon, const String& title, const String& message, Array<String> buttons, int defaultButton) {
	std::vector<std::string> labels;
	for (const String& button : buttons) labels.push_back(button.toUtf8());
	std::vector<SDL_MessageBoxButtonData> data;
	for (int i = 0; i < buttons.length; i++)
		data.push_back({ i == defaultButton ? SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT : SDL_MessageBoxButtonFlags(0), i, labels[static_cast<std::size_t>(i)].c_str() });
	std::string titleText = title.toUtf8(), messageText = message.toUtf8();
	SDL_MessageBoxData box {};
	box.flags = icon == ERROR ? SDL_MESSAGEBOX_ERROR : icon == WARNING ? SDL_MESSAGEBOX_WARNING : SDL_MESSAGEBOX_INFORMATION;
	box.flags |= SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
	box.title = titleText.c_str();
	box.message = messageText.c_str();
	box.numbuttons = buttons.length;
	box.buttons = data.data();
	int chosen = -1;
	if (!SDL_ShowMessageBox(&box, &chosen)) {
		System::err->println(title + u"\n"_s + message);
		return -1;
	}
	return chosen;
}

} // namespace platform
