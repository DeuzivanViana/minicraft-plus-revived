# Guide for coding agents

Minicraft+ is a port of a Java game to C++20 and SDL3, for Linux and Android. Its owner, Deuzivan, writes in Brazilian Portuguese: answer in
Portuguese, but keep code, comments, commits and guides in English.

Read [docs/architecture.md](docs/architecture.md) before changing how parts work together, and [docs/modding.md](docs/modding.md) before
anything about mods ([docs/modding-interface.md](docs/modding-interface.md) for their screens and commands,
[docs/modding-world.md](docs/modding-world.md) for land, rules and events). Designs and plans of past work are in `docs/superpowers`.

## Rules that must not be broken

1. **The original game stays as it is.** Mechanics, items, recipes, creatures, texts and sprites are those of the Java version. A bug that
   the Java version has too, and whose fix would change how the game plays, goes into [docs/original-bugs.md](docs/original-bugs.md) instead.
2. **The same seed creates the same land.** Build only with clang, and do not reorder calls to random numbers or arguments that call them.
3. **Old worlds open.** The format of the saves only grows in ways that older worlds do not notice.
4. **`tests/reference` is the proof of 1 to 3.** If one of its tests fails, the change is wrong. Never run `--write-reference` to make a test
   pass. It is only for a change of the output that the owner asked for.
5. **The game does not know its mods.** `src` never mentions `mods/dev`. `runtime` uses nothing above it, `platform` and
   `script` only use `runtime`, and only `script` includes Luau. The test `layers_are_respected` checks it.
6. **Data from outside is hostile.** Messages of the network, saves, resource packs, images and mods can be damaged or made to harm. Limit
   sizes, check names before using them in paths, and show a message instead of closing the game.
7. **No secrets in the repository.** The key that signs the APK is kept elsewhere.

## Commands

    cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DMINICRAFT_TESTS=ON
    cmake --build build
    ctest --test-dir build --output-on-failure -j 4       # all tests, about 20 seconds
    ctest --test-dir build --output-on-failure -R missing # only the tests with this in their name

No screen is needed for the tests. A test that measures time needs a name that ends with `_is_short`, to run alone. Check that the build
succeeded before reading the test results, because CTest runs the old executable after a failed build. The PC version
contains `mods/dev`, which players turn on in Options, Mods. Packages: [platforms/README.md](platforms/README.md).

## How to work

- Write the test first and see it fail for the right reason. `tests/TestWorld.h` starts a complete game without a player.
- Keep each change small and about one subject. Do not clean up or format code that the change does not need.
- Before saying that something works, run it and read the output. Say what was not tested, such as a real phone.
- When a rule here turns out to be wrong or something surprised you, correct this file in the same change.

## Traps

The code keeps the shape of the Java version, on top of the small library in `src/runtime`.

- **Memory:** objects are created with `new` and never deleted; the Boehm garbage collector frees them. It does not look inside `std::`
  containers, so never keep pointers to objects there. Use `ArrayList`, `HashMap` and `Array`.
- **Threads:** start them only with `runtime::Thread`, which registers them with the collector. Chunk generators read `Tiles` and `Biomes`
  while the game runs, so wait for them (`ChunkGenerator::waitUntilIdle`) before changing those lists.
- **Exceptions** are thrown and caught as pointers: `throw new IOException(...)`, `catch (IOException* e)`.
- **Strings** are written `u"text"_s`. Null is a valid `String`.
- **Lambdas** become interfaces with `lambda<Consumer<Item*>>([=](Item* item) { ... })`.
- **`Array<T*> x {0}` has one null element.** An empty array is `newArray<T*>(0)`.
- **Casts:** use `instanceOf<T>(object)` and `cast<T>(object)`, never a C cast. Do not cast a container to one with other elements.
- **Static data** is filled by `initClass()`, called in a fixed order by `ClassInitializer.cpp`. A new class with static data needs a call
  there. A class whose name is saved or logged needs a line in `ClassRegistry.cpp`.
- **Numbers of tiles** (`Tile::id`) of mods change each time the mods are loaded. Save and send names.
- **Languages:** a new text of the game goes into `en-us.json` and `pt-br.json`, and a test compares them.
- **Mods are loaded again while the game runs** (`ModReload`). A new list to which mods add needs a `removeMods` that `ContentMods::reloadAll` calls.
- **Global state of one player**, such as `Game::player`, belongs to a guest while the host works for that guest. A new variable like this has
  to be added to `Guest::exchange`, or guests will change that of the host.
- **Separators of the saves:** `_ , : ; [ ]` cannot be part of a name.
- **CMake finds new source files** by itself when building, but not new tests in old files: run the first command again for those.
