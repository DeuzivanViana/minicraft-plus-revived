#include "platform/Http.h"

#include <SDL3/SDL.h>

namespace platform {

namespace {

// The few parts of the curl interface that are needed.
constexpr int OPTION_WRITE_DATA = 10001, OPTION_URL = 10002, OPTION_USER_AGENT = 10018, OPTION_WRITE_FUNCTION = 20011;
constexpr int OPTION_FOLLOW_LOCATION = 52, OPTION_TIMEOUT = 13, OPTION_NO_SIGNAL = 99, OPTION_FAIL_ON_ERROR = 45;

using Init = void* (*)();
using SetOption = int (*)(void*, int, ...);
using Perform = int (*)(void*);
using Cleanup = void (*)(void*);

std::size_t append(char* data, std::size_t size, std::size_t count, void* target) {
	static_cast<std::string*>(target)->append(data, size * count);
	return size * count;
}

SDL_SharedObject* loadCurl() {
	for (const char* name : { "libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.so", "libcurl.dll" })
		if (SDL_SharedObject* library = SDL_LoadObject(name)) return library;
	return nullptr;
}

} // namespace

bool Http::isAvailable() {
#ifdef SDL_PLATFORM_ANDROID
	return false;
#else
	return true;
#endif
}

String Http::get(const String& url) {
	static SDL_SharedObject* library = loadCurl();
	if (!library) throw new IOException(u"The curl library is not installed"_s);
	auto init = reinterpret_cast<Init>(SDL_LoadFunction(library, "curl_easy_init"));
	auto setOption = reinterpret_cast<SetOption>(SDL_LoadFunction(library, "curl_easy_setopt"));
	auto perform = reinterpret_cast<Perform>(SDL_LoadFunction(library, "curl_easy_perform"));
	auto cleanup = reinterpret_cast<Cleanup>(SDL_LoadFunction(library, "curl_easy_cleanup"));
	void* request = init && setOption && perform && cleanup ? init() : nullptr;
	if (!request) throw new IOException(u"The curl library could not be used"_s);

	std::string content, address = url.toUtf8();
	setOption(request, OPTION_URL, address.c_str());
	setOption(request, OPTION_USER_AGENT, "minicraft-plus");
	setOption(request, OPTION_WRITE_FUNCTION, append);
	setOption(request, OPTION_WRITE_DATA, &content);
	setOption(request, OPTION_FOLLOW_LOCATION, 1L);
	setOption(request, OPTION_NO_SIGNAL, 1L);
	setOption(request, OPTION_TIMEOUT, 15L);
	setOption(request, OPTION_FAIL_ON_ERROR, 1L);
	int error = perform(request);
	cleanup(request);
	if (error != 0) throw new IOException(url + u" could not be downloaded, curl error "_s + error);
	return String::fromUtf8(content);
}

} // namespace platform
