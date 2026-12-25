#include "platform/FileDialog.h"

#include "platform/Window.h"

#include <SDL3/SDL.h>

#include <mutex>
#include <vector>

namespace platform {

namespace {

// The system can answer on a thread of its own, which the garbage collector does not know. So nothing here is an object of the game.
std::mutex lock;
bool open = false, answered = false;
std::string chosen, problem;

void SDLCALL onAnswer(void*, const char* const* files, int) {
	std::lock_guard<std::mutex> guard(lock);
	open = false;
	if (files && !files[0]) return; // Closed without a choice
	answered = true;
	chosen = files ? files[0] : "";
	problem = files ? "" : SDL_GetError();
}

FileDialog::Result* failure(const std::string& message) {
	auto* result = new FileDialog::Result();
	result->error = String::fromUtf8(message);
	return result;
}

} // namespace

void FileDialog::show(const String& description, const String& extension) {
	static std::string name, pattern; // They have to exist until the answer.
	{
		std::lock_guard<std::mutex> guard(lock);
		if (open) return;
		open = true;
		answered = false;
	}
	name = description.toUtf8();
	pattern = extension.toUtf8();
	static SDL_DialogFileFilter filter;
	filter = { name.c_str(), pattern.c_str() };
	int count = 0;
	SDL_Window** windows = SDL_GetWindows(&count);
	SDL_Window* window = windows && count > 0 ? windows[0] : nullptr;
	SDL_free(windows);
	SDL_ShowOpenFileDialog(onAnswer, nullptr, window, &filter, 1, nullptr, false);
}

FileDialog::Result* FileDialog::poll(int maxSize) {
	std::string path, error;
	{
		std::lock_guard<std::mutex> guard(lock);
		if (!answered) return nullptr;
		answered = false;
		path = chosen;
		error = problem;
	}
	if (path.empty()) return failure(error.empty() ? "The system has no file dialog" : error);
	SDL_IOStream* stream = SDL_IOFromFile(path.c_str(), "rb"); // Also reads the `content://` addresses of Android.
	if (!stream) return failure(SDL_GetError());
	std::vector<uint8_t> content;
	uint8_t part[16384];
	while (std::size_t size = SDL_ReadIO(stream, part, sizeof part)) {
		content.insert(content.end(), part, part + size);
		if (content.size() > static_cast<std::size_t>(maxSize)) break;
	}
	bool complete = SDL_GetIOStatus(stream) == SDL_IO_STATUS_EOF;
	SDL_CloseIO(stream);
	if (content.size() > static_cast<std::size_t>(maxSize)) return failure("The file is too large");
	if (!complete) return failure("The file could not be read");
	Array<uint8_t> bytes(static_cast<int>(content.size()));
	std::copy(content.begin(), content.end(), bytes.data());
	auto* result = new Result();
	result->file = new ByteStream(bytes);
	return result;
}

} // namespace platform
