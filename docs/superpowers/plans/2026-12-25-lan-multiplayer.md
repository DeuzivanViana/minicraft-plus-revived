# LAN multiplayer implementation plan

**Goal:** Up to three guests play in the world of a host on the same network.

**Architecture:** The host runs the game for everybody and sends each guest its finished picture. The globals that belong to one player are
exchanged while the tick or the picture of a guest runs. `platform` holds the encrypted connection, `src/minicraft/multiplayer` the rest.

**Tech stack:** Mbed TLS 3.6.8 (TLS 1.3, PSK with ephemeral key exchange), zstd 1.5.7.

**Spec:** [design](../specs/2026-12-25-lan-multiplayer-design.md)

## Global constraints

- Port 4225. 3 guests, 4 connections in handshake, 10 s for the handshake, 10 s of silence. Protocol version 1.
- Guest to host messages up to 4 KB, host to guest up to 1 MB. At most 30 pictures per second.
- Code: 8 characters of `ABCDEFGHJKLMNPQRSTUVWXYZ23456789`. PBKDF2-HMAC-SHA256, 200 000 rounds, 16 bytes of salt.
- The reference tests do not change. No pointer to a game object in a `std::` container.

## Tasks

1. **Encrypted connection** (`src/platform/SecureConnection.*`, `tests/ConnectionTest.cpp`): `SecureListener::open(port, code)`, `accept()`,
   `SecureConnection::connect(address, port, code)`, `update()`, `send`, `receive`. Tests: messages arrive, wrong code, too long message,
   garbage instead of a handshake, public addresses.
2. **Messages** (`multiplayer/Message.*`, `multiplayer/FrameCodec.*`, `tests/MultiplayerTest.cpp`): bounds-checked reader; pictures compressed
   against the one before. Tests: truncated and random bytes never crash.
3. **One tick for several players** (`Updater`, `Level`, `Player`, `Mob`, `Bed`, `ChunkGenerator`, `SignTileEntity`): players are hurt, sleep
   and load land on their own. Tests: each of these with a second player.
4. **Host** (`multiplayer/Host.*`, `multiplayer/Guest.*`): joining, ticking, pictures, sounds, saving. Tests: a guest walks, opens its
   inventory, is hurt, leaves and comes back; the world goes on while the host is in a menu; actions outside of the list do nothing.
5. **Client** (`multiplayer/Client.*`, `screen/RemoteGameDisplay.*`, `screen/MultiplayerDisplay.*`, `screen/HostDisplay.*`, `TouchControls`).
6. **Android permission, texts, guides.**

## Review focus

- A guest disconnects while asleep, dead, riding or in a chest: the world goes on and nobody else is stuck.
- The host quits to the title or closes the game: guests get a message.
- Host and guest have screens of different widths.
- A damaged file of a guest: the guest is refused with a message, and the file is kept.
- The network is slower than the pictures.
