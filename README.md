# Nether Water

A native LeviLauncher (Android) mod that lets you place water from a water bucket in the Nether without it evaporating.

> **Status: working** on Minecraft 26.70 arm64: water from a bucket can be placed in the Nether without evaporating. Effects on lava, ice and other mechanics have not been checked.

## Requirements

| Item | Details |
|---|---|
| Game | Minecraft Bedrock **26.70**, arm64 |
| Launcher | LeviLauncher for Android |
| Mode | **Single player** only |

Only 26.70 is confirmed. On other versions the mod searches for the function by its byte pattern and patches it only if there is exactly one match. This is untested, and it changes nothing if the search fails.

## Installation

1. Download `nether_water.levipack` from this repository's **Releases** tab.
2. Import it through the LeviLauncher mod menu.
3. Close the game completely, then open it again.
4. Enter a world, go to the Nether and try placing water.

Back up your world first.

## Usage

The module is called **Nether Water (eksperimen)** in the mod menu and is enabled by default. Disabling it restores the original instruction.

## Log messages

The mod shows no on-screen text. Messages are written to the log, in Indonesian.

| Message | Meaning |
|---|---|
| `patch getter aktif, coba taruh air di Nether` | Patch applied |
| `patch dimatikan` | Original instruction restored |
| `pencarian pola, hasil = N` | 26.70 address did not match; N matches found by pattern search |
| `fungsi tidak ditemukan, tidak diubah` | No unique match, nothing changed |
| `patch gagal, errno = ...` | The system refused the code change |
| `libminecraftpe.so tidak ditemukan` | The game library is not loaded |

## How it works

The function at `0x1049f5d0` reads the byte at `+0x178`, which is used to decide whether water evaporates. The mod replaces one instruction (4 bytes) so that it always returns `false`:

```
ldrb w0, [x0, #0x178]   ->   mov w0, wzr
```

## Technical notes (26.70 arm64, RVA addresses)

| Address / offset | Description |
|---|---|
| `0x1049f5d0` | Patched getter (confirmed working) |
| `0x1008f4ac` | Bucket function that calls it before the evaporation particles |
| `+0x178` | Byte read by the getter; still 0 when the constructor returns |
| `+0x177` | Not the evaporation flag (tested) |

## Repository layout

```
.github/workflows/build.yml   Automated build and release
src/NetherWaterMod.cpp        Mod source
src/GameOffsets.hpp           Old offsets, no longer used
CMakeLists.txt                Build configuration
manifest.json                 Mod info
```

## Building

The mod is built with GitHub Actions, so no PC is needed. Commit and push your changes, then check the **Actions** tab. Builds from the default branch are published to **Releases** automatically.

The mod uses the Preloader API from [LiteLDev/preloader-android](https://github.com/LiteLDev/preloader-android), commit `cc08b40a31471d3e2dedb267f5f17b28da2b0604`.

## Limitations

- Not tested in multiplayer, Realms or servers, and not intended for them.
- Everything that calls the patched function is affected, which may include lava flow. This has not been checked.
- A game update can change the function or the object layout. The pattern search then fails or may no longer be correct.
