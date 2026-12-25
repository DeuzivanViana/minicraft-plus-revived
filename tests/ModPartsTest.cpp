#include "TestFramework.h"
#include "TestWorld.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/ModOption.h"
#include "minicraft/mod/chat/Chat.h"
#include "minicraft/mod/ui/PlayerInterface.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/ModsDisplay.h"
#include "minicraft/screen/ResourcePackDisplay.h"

#include <filesystem>
#include <fstream>

using namespace minicraft;
namespace fs = std::filesystem;

/** What mods bring besides content: sounds, options, translations, and other mods that they need. */

namespace {

fs::path modsFolder() { return fs::path(Game::gameDir.toUtf8()) / "mods"; }

void write(const fs::path& path, const std::string& content) {
	fs::create_directories(path.parent_path());
	std::ofstream(path, std::ios::binary) << content;
}

/** `more` is added to mod.json. */
void writeMod(const std::string& id, const std::string& more = "", const std::string& version = "1") {
	write(modsFolder() / id / "mod.json", R"({"api": 4, "id": ")" + id + R"(", "name": ")" + id + R"(", "version": ")" + version + "\"" + (more.empty() ? "" : ", " + more) + "}");
}

/** A command `/test` that runs a script. */
void writeCommand(const std::string& id, const std::string& body, const std::string& name = "test") {
	write(modsFolder() / id / "commands.json", R"([{"name": ")" + name + R"(", "help": "Tests it", "script": "main"}])");
	write(modsFolder() / id / "scripts/main.luau", "function " + name + "(player, words)\n" + body + "\nend");
}

void writeItem(const std::string& id, const std::string& name, const std::string& more = "") {
	write(modsFolder() / id / "items.json", R"([{"name": ")" + name + "\"" + R"(, "type": "material")" + more + "}]");
	fs::create_directories(modsFolder() / id / "textures/item");
	fs::copy_file(fs::path(TEST_EXAMPLE_MOD) / "textures/item/ruby.png", modsFolder() / id / "textures/item" / (name + ".png"), fs::copy_options::overwrite_existing);
}

std::string wav(int samples, int rate = 44100, int channels = 1) {
	std::string bytes = "RIFF....WAVEfmt ";
	auto number = [&](int value, int size) {
		for (int i = 0; i < size; i++) bytes += static_cast<char>(value >> (8 * i));
	};
	for (auto [value, size] : {std::pair {16, 4}, {1, 2}, {channels, 2}, {rate, 4}, {rate * 2 * channels, 4}, {2 * channels, 2}, {16, 2}}) number(value, size);
	bytes += "data";
	number(samples * 2, 4);
	return bytes + std::string(static_cast<size_t>(samples) * 2, '\1');
}

ContentMod* find(const String& id) {
	for (ContentMod* mod : *ContentMods::getAll())
		if (mod->id.equals(id)) return mod;
	return nullptr;
}

String errorOf(const String& id) { return find(id)->error; }

void start() {
	fs::remove_all(modsFolder());
	test::createWorld(u"Parts"_s);
	test::tickUntil([] { return !ChunkWaitDisplay::isNeeded() && Game::currentDisplay == nullptr; });
}

std::string run(const String& command) {
	PlayerInterface::current->messageTimes->clear();
	Updater::tick();
	Chat::submit(command);
	ArrayList<ChatMessage*>* messages = PlayerInterface::current->messages;
	return messages->isEmpty() ? "" : messages->get(messages->size() - 1)->text.toUtf8();
}

JSONObject* readLanguage(const std::string& name) {
	return new JSONObject(readTextFile(String::fromUtf8((fs::path(TEST_INTERFACE_MOD) / "../../data/assets/localization" / (name + ".json")).string())));
}

} // namespace

TEST(mods_have_sounds) {
	fs::remove_all(modsFolder());
	writeMod("noise");
	write(modsFolder() / "noise/sounds/big boom.wav", wav(100));
	write(modsFolder() / "noise/sounds/notes.txt", "x");
	ContentMods::reloadAll();
	CHECK_EQUAL(errorOf(u"noise"_s), u""_s);
	CHECK(Sound::getSound(u"noise/big boom"_s) != nullptr);
	CHECK_EQUAL(find(u"noise"_s)->getSoundKey(u"big boom"_s), u"noise/big boom"_s);
	CHECK_EQUAL(find(u"noise"_s)->getSoundKey(u"craft"_s), u"craft"_s);
	ResourcePackDisplay::reloadResources();
	CHECK(Sound::getSound(u"noise/big boom"_s) != nullptr);
	CHECK(Sound::getSound(u"craft"_s) != nullptr);
	fs::remove_all(modsFolder());
	ContentMods::reloadAll();
	CHECK(Sound::getSound(u"noise/big boom"_s) == nullptr);
	CHECK(Sound::getSound(u"craft"_s) != nullptr);
}

TEST(damaged_sounds_of_mods_are_refused) {
	for (const std::string& bytes : {std::string("nonsense"), wav(100, 22050), wav(100, 44100, 3), wav(700'000), wav(10).substr(0, 30)}) {
		fs::remove_all(modsFolder());
		writeMod("noise");
		write(modsFolder() / "noise/sounds/boom.wav", bytes);
		ContentMods::reloadAll();
		CHECK(errorOf(u"noise"_s).startsWith(u"sounds/boom.wav: "_s));
		CHECK(Sound::getSound(u"noise/boom"_s) == nullptr);
	}
	fs::remove_all(modsFolder());
	writeMod("noise");
	write(modsFolder() / "noise/sounds/Boom_1.wav", wav(10));
	ContentMods::reloadAll();
	CHECK(errorOf(u"noise"_s).contains(u"Boom_1"_s));
}

TEST(mods_have_options) {
	start();
	const std::string options = R"("options": [{"name": "hard", "title": "Hard mode", "type": "toggle", "default": true},
		{"name": "bosses", "title": "Bosses", "type": "number", "min": 1, "max": 9, "default": 3},
		{"name": "color", "title": "Color", "type": "choice", "choices": ["red", "blue"]}])";
	writeMod("options", options);
	writeCommand("options", "return `{mod.option('hard')} {mod.option('bosses')} {mod.option('color')}`");
	ContentMods::reloadAll();
	CHECK_EQUAL(errorOf(u"options"_s), u""_s);
	CHECK_EQUAL(run(u"/test"_s), std::string("true 3 red"));

	ContentMod* mod = find(u"options"_s);
	mod->options->get(0)->set(0);
	mod->options->get(1)->set(9);
	mod->options->get(2)->set(1);
	ModOption::save(mod);
	CHECK_EQUAL(run(u"/test"_s), std::string("false 9 blue")); // At once
	ContentMods::reloadAll();
	CHECK_EQUAL(run(u"/test"_s), std::string("false 9 blue"));

	write(modsFolder() / "options.json", R"({"options": {"hard": 5, "bosses": 100, "color": "green", "gone": 1}, "other": {"x": 1}})");
	ContentMods::reloadAll();
	CHECK_EQUAL(run(u"/test"_s), std::string("true 3 red")); // Wrong values are not used.
	ModOption::save(find(u"options"_s));
	std::ifstream file(modsFolder() / "options.json");
	CHECK(std::string(std::istreambuf_iterator<char>(file), {}).find("\"other\"") != std::string::npos); // Of a mod that is not here now
	file.close();
	write(modsFolder() / "options.json", "nonsense");
	ContentMods::reloadAll();
	CHECK_EQUAL(run(u"/test"_s), std::string("true 3 red"));
}

TEST(wrong_options_are_refused) {
	auto check = [](const std::string& option, const String& message) {
		fs::remove_all(modsFolder());
		writeMod("options", "\"options\": [" + option + "]");
		ContentMods::reloadAll();
		CHECK(ContentMods::getAll()->get(0)->error.contains(message));
	};
	check(R"({"name": "Hard", "title": "x", "type": "toggle"})", u"name"_s);
	check(R"({"name": "x", "title": "x", "type": "text"})", u"toggle, number or choice"_s);
	check(R"({"name": "x", "title": "x", "type": "number", "min": 5, "max": 1})", u"max"_s);
	check(R"({"name": "x", "title": "x", "type": "number", "min": 0, "max": 100000})", u"values"_s);
	check(R"({"name": "x", "title": "x", "type": "choice", "choices": []})", u"choices"_s);
	check(R"({"name": "x", "title": "x", "type": "choice", "choices": ["a"], "default": "b"})", u"default"_s);
	check(R"({"name": "x", "title": "x", "type": "toggle"}, {"name": "x", "title": "x", "type": "toggle"})", u"twice"_s);
	fs::remove_all(modsFolder());
	start();
	writeMod("options");
	writeCommand("options", "mod.option('nothing')");
	ContentMods::reloadAll();
	run(u"/test"_s);
	CHECK(errorOf(u"options"_s).contains(u"nothing"_s));
}

TEST(mods_use_the_content_of_others) {
	fs::remove_all(modsFolder());
	writeMod("a-first", R"("needs": [{"id": "z-library", "version": "1.2"}])"); // Is found first, and loaded last.
	write(modsFolder() / "a-first/recipes.json", R"([{"station": "hands", "makes": "z-library/crystal", "needs": {"Wood": 1}}])");
	writeMod("z-library", "", "1.10");
	writeItem("z-library", "crystal");
	ContentMods::reloadAll();
	CHECK_EQUAL(errorOf(u"z-library"_s), u""_s);
	CHECK_EQUAL(errorOf(u"a-first"_s), u""_s);
	CHECK(Items::contains(u"z-library/crystal"_s));

	writeMod("a-first"); // Without saying that it needs the other one
	ContentMods::reloadAll();
	CHECK(errorOf(u"a-first"_s).contains(u"There is no item"_s));
}

TEST(mods_without_what_they_need_are_off) {
	auto load = [] {
		ContentMods::reloadAll();
		return errorOf(u"user"_s);
	};
	fs::remove_all(modsFolder());
	writeMod("user", R"("needs": [{"id": "library", "version": "2.1"}])");
	CHECK(load().contains(u"library 2.1"_s));
	writeMod("library", "", "2.0.9");
	CHECK(load().contains(u"library 2.1"_s));
	writeMod("library", "", "2.1");
	CHECK_EQUAL(load(), u""_s);
	ContentMods::setEnabled(find(u"library"_s), false);
	CHECK(load().contains(u"library"_s));
	ContentMods::setEnabled(find(u"library"_s), true);
	write(modsFolder() / "library/items.json", "nonsense");
	CHECK(load().contains(u"library"_s));

	fs::remove_all(modsFolder());
	writeMod("user", R"("needs": [{"id": "middle"}])");
	writeMod("middle", R"("needs": [{"id": "user"}])");
	CHECK(load().contains(u"each other"_s));
	CHECK(!errorOf(u"middle"_s).isEmpty());
	writeMod("user", R"("needs": [{"id": "user"}])");
	CHECK(!load().isEmpty());
	writeMod("user", R"("needs": [{"id": "../x"}])");
	ContentMods::reloadAll();
	CHECK(!ContentMods::getAll()->get(1)->error.isEmpty());
}

TEST(turning_off_a_needed_mod_loads_all_again) {
	fs::remove_all(modsFolder());
	writeMod("library");
	writeMod("user", R"("needs": [{"id": "library"}])");
	writeMod("alone");
	ContentMods::reloadAll();
	ContentMods::setEnabled(find(u"alone"_s), false);
	CHECK(ContentMods::applyInterfaces());
	ContentMods::setEnabled(find(u"library"_s), false);
	CHECK(!ContentMods::applyInterfaces());
}

TEST(mods_are_translated) {
	start();
	writeMod("words", R"("description": "Many words", "interface": "main", "keys": [{"name": "k", "key": "K", "title": "Key"}])");
	writeItem("words", "red stone", R"(, "title": "Red stone")");
	writeCommand("words", "return mod.text('Hello') .. mod.text('Other')");
	write(modsFolder() / "words/lang/pt-br.json", R"({"Hello": "Olá", "Red stone": "Pedra vermelha", "Many words": "Muitas palavras", "Key": "Tecla", "Tests it": "Testa"})");
	write(modsFolder() / "words/lang/fr-fr.json", "nonsense");
	ContentMods::reloadAll();
	ContentMod* mod = find(u"words"_s);
	CHECK_EQUAL(mod->error, u""_s);
	Item* item = Items::get(u"words/red stone"_s);
	auto change = [](const String& language) {
		Localization::changeLanguage(language);
		ContentMods::updateLanguage();
	};
	CHECK(item->getDisplayName().contains(u"Red stone"_s));
	CHECK_EQUAL(run(u"/test"_s), std::string("HelloOther"));
	change(u"pt-br"_s);
	CHECK(item->getDisplayName().contains(u"Pedra vermelha"_s));
	CHECK_EQUAL(Localization::getLocalized(u"WORDS/K"_s, Array<Object*>()), u"Tecla"_s);
	CHECK_EQUAL(mod->translate(mod->description), u"Muitas palavras"_s);
	CHECK_EQUAL(run(u"/test"_s), std::string("OláOther"));
	CHECK_EQUAL(Chat::find(u"test"_s)->getHelp(), u"Testa"_s);
	ContentMods::reloadAll();
	CHECK(Items::get(u"words/red stone"_s)->getDisplayName().contains(u"Pedra vermelha"_s));
	change(u"fr-fr"_s); // Damaged, so the texts stay in English.
	CHECK(Items::get(u"words/red stone"_s)->getDisplayName().contains(u"Red stone"_s));
	change(u"en-us"_s);
}

TEST(game_speaks_brazilian_portuguese) {
	auto english = readLanguage("en-us");
	auto portuguese = readLanguage("pt-br");
	auto count = [](const String& text) {
		int found = 0;
		for (int i = 0; i < text.length(); i++) found += text.charAt(i) == u'%';
		return found;
	};
	for (String key : *english->keySet()) {
		if (!portuguese->has(key)) std::printf("missing: %s\n", key.toUtf8().c_str());
		CHECK(portuguese->has(key));
		CHECK_EQUAL(count(portuguese->getString(key)), count(english->getString(key))); // The places of names and numbers
	}
	Localization::changeLanguage(u"pt-br"_s);
	CHECK(Items::get(u"Wood Sword"_s)->getDisplayName().contains(u"Espada de Madeira"_s));
	CHECK(Items::get(u"Gem Pickaxe"_s)->getDisplayName().contains(u"Picareta de Gema"_s));
	Localization::changeLanguage(u"en-us"_s);
	CHECK(Items::get(u"Wood Sword"_s)->getDisplayName().contains(u"Wood Sword"_s));
}

TEST(mods_of_the_repository_are_translated) {
	for (const std::string& folder : {std::string(TEST_INTERFACE_MOD), std::string(TEST_EXAMPLE_MOD)}) {
		auto* texts = new JSONObject(readTextFile(String::fromUtf8(folder + "/lang/pt-br.json")));
		for (const auto& file : fs::directory_iterator(folder + "/scripts")) {
			std::ifstream stream(file.path());
			const std::string script(std::istreambuf_iterator<char>(stream), {});
			for (const std::string& call : {std::string("T(\""), std::string("mod.text(\"")}) {
				for (size_t at = script.find(call); at != std::string::npos; at = script.find(call, at + 1)) {
					const size_t from = at + call.size();
					String text = String::fromUtf8(script.substr(from, script.find('"', from) - from));
					if (!texts->has(text)) std::printf("not translated: %s\n", text.toUtf8().c_str());
					CHECK(texts->has(text));
				}
			}
		}
	}
}
