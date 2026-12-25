#include "TestFramework.h"

#include "minicraft/core/ClassRegistry.h"
#include "minicraft/core/Game.h"
#include "minicraft/util/Logging.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cstring>
#include <filesystem>

namespace test {

std::vector<Test>& tests() {
	static std::vector<Test> list;
	return list;
}

void fail(const char* file, int line, const std::string& message) {
	throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + message);
}

bool Reference::writing = false;

Reference::Reference(const std::string& file) : path(std::string(TEST_REFERENCE_FOLDER) + "/" + file) {
	std::ifstream input(path);
	std::string name, value;
	while (input >> name >> value) values[name] = value;
}

Reference::~Reference() {
	if (!writing) return;
	std::ofstream output(path);
	for (const auto& [name, value] : values) output << name << " " << value << "\n";
}

void Reference::check(const std::string& name, const std::string& value) {
	if (writing) values[name] = value;
	else if (values[name] != value) fail(path.c_str(), 0, name + " is " + value + ", expected " + values[name]);
}

static std::filesystem::path folder;

runtime::String temporaryFolder() { return runtime::String::fromUtf8(folder.string()); }

} // namespace test

/** Usage: minicraft-tests [--list] [--write-reference] [test name...] */
int main(int argc, char** argv) {
	using namespace minicraft;
	std::vector<std::string> wanted;
	for (int i = 1; i < argc; i++) {
		if (!std::strcmp(argv[i], "--list")) {
			for (const auto& test : test::tests()) std::printf("%s\n", test.name);
			return 0;
		}
		if (!std::strcmp(argv[i], "--write-reference")) test::Reference::writing = true;
		else wanted.push_back(argv[i]);
	}

	SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
	SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
	test::folder = std::filesystem::temp_directory_path() / ("minicraft-tests-" + std::to_string(SDL_GetPerformanceCounter()));
	std::filesystem::create_directories(test::folder);

	int failures = 0;
	std::size_t executed = 0;
	initializeMemory();
	try {
		registerClasses();
		initializeCoreClasses();
		Game::load(Array<String> {u"--savedir"_s, test::temporaryFolder()});
		for (const auto& test : test::tests()) {
			if (!wanted.empty() && std::find(wanted.begin(), wanted.end(), test.name) == wanted.end()) continue;
			executed++;
			std::string error;
			int64_t start = System::nanoTime();
			try {
				test.run();
			} catch (const std::exception& exception) {
				error = exception.what();
			} catch (Throwable* exception) {
				error = "exception " + exception->toString().toUtf8();
			}
			std::printf("%s %s (%.0f ms)%s%s\n", error.empty() ? "PASS" : "FAIL", test.name,
				static_cast<double>(System::nanoTime() - start) / 1e6, error.empty() ? "" : "\n  ", error.c_str());
			std::fflush(stdout);
			if (!error.empty()) failures++;
		}
	} catch (Throwable* exception) {
		std::printf("FAIL to start: %s\n", exception->toString().toUtf8().c_str());
		failures++;
	}
	if (executed < wanted.size() && failures == 0) {
		std::printf("FAIL: a requested test does not exist\n");
		failures++;
	}
	std::error_code ignored;
	std::filesystem::remove_all(test::folder, ignored);
	std::fflush(stdout);
	System::exit(failures == 0 ? 0 : 1);
}
