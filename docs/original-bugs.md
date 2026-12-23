# Bugs of the original game

These bugs come from the Java version.

## Not fixed, because a fix would change how the game plays

- **Only the closest tiles change with time.** `Level::tick` picks ten tiles per tick within 4 tiles of the player. The offset was
  probably meant to reach 64 tiles, but it is added before the division by 16 (`(offset + player->x) >> 4`). Plants farther away do not
  grow, and grass farther away does not spread.
- **The same seed gives different details.** The kinds of land depend only on the seed, but the trees, the flowers, the ores and the stairs
  of the endless land use a random number that is new each time.
- **The kinds of trees change when a world is loaded.** `Level` chooses them at random and they are not saved.

## Fixed

- **Empty mines.** When a world was loaded, the land below stairs that had not been visited was marked as generated. It became a plain of
  grass (`Load::loadWorldInf`).
- **Stairs without a way back.** The land above stairs was not saved when only the lower level had been visited, and was generated again
  without the stairs (`Level::linkChunk`).
- **Cuts in the land.** After loading, each level used the seed of the world instead of its own, so new land did not fit the old land.
- **Wrong part of the land marked** for stairs at negative coordinates, because of a division that rounds towards zero.
- **Deleted worlds stayed on the disk.** Only the files of the folder were deleted, not the folders of the levels.
- **World names** such as `..` pointed to other folders.
- **A damaged world closed the game.** It now shows a message and changes nothing.
