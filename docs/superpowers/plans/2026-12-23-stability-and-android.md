# Stability and Android Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A stutter-free, safer game and an arm64 APK with themed touch controls, built from the same repository as the PC version.

**Architecture:** Chunk content depends only on the seed and the position, so it is generated on worker threads in a private `ChunkManager` and published on the game thread, which still links stairs between levels. Saves are formatted from a snapshot and written by one writer thread. Touch controls press the actions of `InputHandler`, so no game rule knows about touch.

**Tech Stack:** C++20, clang, CMake, SDL 3.4.2, Boehm GC 8.2.8, CTest, Gradle with the Android NDK 28.2.

**Spec:** `docs/superpowers/specs/2026-12-23-stability-and-android-design.md`

## Global Constraints

- Mechanics, items, recipes, mobs, texts, sprites, sounds and displays of the original stay. A bug shared with the Java version that changes a mechanic is listed, not fixed.
- Save format unchanged, byte for byte per file.
- Code, comments and README in English. Clang only.
- Threads only through `runtime::Thread`; no pointers to collected objects inside standard containers.
- arm64-v8a, `minSdk 24`, landscape, no permissions.
- `mods/dev` stays optional, off on Android, and unknown to the game.

## Review Focus

- The player keeps running into chunks that are not ready (fast boat, slow phone): the game covers the screen and never lets the player walk on them.
- The disk fills up during a save: the old files stay and the player is told.
- The game is sent to the background during a save, or while a world is loading: no lost world, no half world.
- A finger lifts outside its button, or a call interrupts a touch: no action stays pressed.
- A world folder with missing or cut chunk files: an error message, not a closed game.

## Files

| File | Responsibility |
| --- | --- |
| `src/minicraft/level/ChunkGenerator.{h,cpp}` | worker threads that generate chunks |
| `src/minicraft/level/ChunkManager.{h,cpp}` | flat chunk storage, publishing, changed flag |
| `src/minicraft/screen/ChunkWaitDisplay.{h,cpp}` | cover while the area is generated |
| `src/minicraft/saveload/SaveWriter.{h,cpp}` | batches of files, written in the background, replaced when complete |
| `src/minicraft/touch/TouchControls.{h,cpp}` | layout, fingers and drawing of the buttons |
| `src/minicraft/touch/TouchLayout.{h,cpp}` | pure geometry: window, mode, margin and cutouts to rectangles |
| `tests/` | `TestFramework.h` and one file per subject, one executable, one CTest entry per test |
| `platforms/android`, `platforms/desktop` | packaging |

The touch code uses displays, items and actions of the game, so it lives in `src/minicraft/touch` instead of `src/platform/touch`.

---

### Task 1: Test harness and reference data

**Files:** Create `tests/CMakeLists.txt`, `tests/TestFramework.h`, `tests/main.cpp`, `tests/WorldGenerationTest.cpp`, `tests/reference/chunks.txt`; modify `CMakeLists.txt`, `src/minicraft/level/LevelGen.{h,cpp}`, the biomes that use `new Random(System::nanoTime())`.

**Interfaces — Produces:** `TEST(name) { ... }`, `CHECK(condition)`, `CHECK_EQUAL(a, b)`; `Random* LevelGen::tileRandom(int x, int y)`, which returns `new Random(System::nanoTime())` unless `LevelGen::fixedTileSeed` is set; option `MINICRAFT_TESTS`; source list `MINICRAFT_SOURCES` shared by game and tests.

- [ ] Write `chunks_match_reference`: for seeds 1, 77 and -5, six levels, chunks (-3,2), (0,0), (5,-7), hash ids and data of the 4096 tiles and compare with the reference file.
- [ ] Generate the reference with the unchanged algorithm (`minicraft-tests --write-reference`); run twice, expect equal files. Commit.

### Task 2: Generation on worker threads

**Files:** Create `ChunkGenerator`; modify `ChunkManager`, `LevelGen`, `LevelNoise`, `Level`, `Tiles`. Test: `tests/WorldGenerationTest.cpp`.

**Interfaces — Produces:**
- `static ChunkManager::Chunk* LevelGen::createChunk(int x, int y, int level, int64_t seed)`: pure, thread-safe, returns a chunk at `CHUNK_STAGE_UNFINISHED_STAIRS`.
- `static void ChunkGenerator::request(ChunkManager*, int x, int y, int level, int64_t seed)`, `static void ChunkGenerator::publish()`, `static void ChunkGenerator::waitUntilIdle()`.
- `bool Level::isAreaReady(int tileX, int tileY)`: the chunks within 24 tiles horizontally and 16 vertically are done.

- [ ] Tests: `created_chunk_matches_reference`; `parallel_generation_matches_reference`; `chunks_link_stairs` (each Stairs Down has a Stairs Up below); `teleport_tick_is_short` (no `loadChunksAround` call over 16 ms after a jump of 1000 tiles).
- [ ] Implement. `LevelNoise` computes each of its 100 planes on first use. `Tiles::get(String)` uses a map from upper-case name to tile; the first tile in the old search order wins. A chunk is finished only when the chunks around it, inside the window, are generated; nearest first, within 4 ms per tick. The child level keeps passing its own seed to the parent, like the original.
- [ ] Run all tests, commit.

### Task 3: Cover while waiting

**Files:** Create `ChunkWaitDisplay`; modify `Updater`, `Player`, `LevelTransitionDisplay`. Test: `tests/ChunkWaitTest.cpp`.

- [ ] Tests: `teleport_shows_cover_until_ready`; `player_does_not_move_while_waiting`; `level_change_waits_for_area`.
- [ ] Implement with the squares of `LevelTransitionDisplay`. Limit accumulated time in `Initializer::run` to 0.5 s, so that the game does not fast-forward after a stop. Commit.

### Task 4: Background, interruption-proof saves

**Files:** Create `SaveWriter`; modify `Save`, `Load`, `WorldSelectDisplay`, `Updater`, `Game`, `runtime/Files`. Test: `tests/SaveTest.cpp`.

**Interfaces — Produces:** `class SaveBatch { void add(String path, Supplier<String>* content); }`, `static void SaveWriter::submit(SaveBatch*)`, `static void SaveWriter::waitUntilIdle()`, `static void SaveWriter::poll()` (game thread; shows the notifications), `static int SaveWriter::failAfter` (test only).

- [ ] Tests: `saved_files_match_reference` (world written by the old code, committed as hashes); `second_save_writes_only_changed_chunks`; `interrupted_save_keeps_world_loadable` (stop after every n-th file); `failed_save_keeps_old_files_and_notifies`; `load_waits_for_pending_save`; `save_call_is_short` (under 16 ms with 333 chunks).
- [ ] Implement: write every file as `<name>.tmp`, then rename all, the level index last. Changed flags are cleared when the snapshot is taken and set again if the batch fails. Files of a world that was loaded from an older version are all written. Commit.

### Task 5: Bugs and security

**Files:** as found. Tests: `tests/RobustnessTest.cpp`.

- [ ] Tests: `deleting_world_removes_level_folders`; `world_names_cannot_leave_saves` (`.`, `..`, `a/b`, `a\b`); `cut_chunk_file_reports_error`; `zip_with_huge_entry_is_refused` (limit 64 MiB per entry); `huge_image_is_refused` (limit 8192 x 8192); `random_bytes_do_not_crash` for zip, PNG, JSON and save files.
- [ ] Build and run the tests and a scripted game with the address, undefined-behaviour and thread sanitizers; fix each finding test-first.
- [ ] Write `docs/original-bugs.md` with the bugs shared with the Java version. Commit.

### Task 6: Rendering and memory

- [ ] Measure with `perf` ticks and frames before and after each change; keep only changes that win. Candidates: flat chunk storage, repeated lookups in `InputHandler::getMappedKey`, objects per sprite. Test: `rendering_matches_reference` hashes a frame of a fixed scene. Commit.

### Task 7: Touch controls

**Files:** Create `TouchLayout`, `TouchControls`; modify `Window`, `Initializer`, `InputHandler`, `Renderer`, `Screen`, `Settings`, `Save`, `Load`, `Menu`, `Display` and displays with special keys, option displays, `en-us.json`. Test: `tests/TouchTest.cpp`.

**Interfaces — Produces:** `Window::Listener::touch(int64_t finger, TouchPhase phase, float x, float y)`; `InputHandler::setAction(String action, bool pressed)`; `Array<TouchAction*> Display::getTouchActions()` (label and key of the actions of a display, such as copy, rename and delete of worlds); `Window::present(Image* game, Rect, Image* controls, Rect)`; settings `touchlayout` (side panels first) and `touchmargin` (0 to 40, step 2, 4 first).

- [ ] Tests: `side_panels_never_cover_game` for 16:9, 18:9, 20:9, 4:3 and all margins; `full_screen_keeps_height` (192 high, width by aspect); `margin_moves_buttons`; `cutout_is_added_to_margin`; `move_and_attack_together`; `diagonal_pad`; `lifting_outside_releases`; `cancel_releases_all`; `hold_drop_drops_stack`; `tap_selects_then_confirms`; `drag_scrolls_menu`; `controller_hides_controls`; `settings_are_saved`.
- [ ] Implement, view each display in both layouts as an image, commit.

### Task 8: Android

**Files:** Create `platforms/android` (Gradle project with the SDL Java sources taken from the downloaded SDL); modify `CMakeLists.txt`, `Resources`, `FileHandler`, `Window`, `Http`, `Initializer`.

- [ ] Package `data` as assets and copy it to the internal folder when the version changes, because the game lists folders.
- [ ] Save and pause on `SDL_EVENT_WILL_ENTER_BACKGROUND`; stop the sound; back button is the pause key; keyboard only for text entries.
- [ ] `./gradlew assembleRelease` gives a signed arm64 APK with no permission (`aapt2 dump permissions`). Try it on an x86_64 build in the emulator. Commit.

### Task 9: Repository

- [ ] Move packaging to `platforms/desktop`, rewrite the README sections, extend the workflow with tests, Linux packages and the APK. Commit, open the pull request, run every test, deliver the APK.
