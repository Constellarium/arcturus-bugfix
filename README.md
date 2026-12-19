# Arcturus Bug Fixes

This repository contains bug fixes for *Arcturus: The Curse and Loss of Divinity*, built from the Visual C++ 6.0 source for every supported release. See [BUGS.md](BUGS.md) for the full list of documented and fixed bugs.

This repository does not ship with any assets from the game or Microsoft toolchains. For most releases, your own copy of the game executable is required so the build can extract its embedded resources (icons, dialogs, and launcher assets).

Note that built executables are dependent on arcturus-decomp and its code matching progress. You should not expect perfect results from releases that don't have a 100% code match yet. If you come across a bug, please join the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ) and/or submit a PR.

## Targets

### Game executables
| Target | Release | Output |
| --- | --- | --- |
| `jp-dvd` | Japan DVD | `ArcExe.exe` |
| `jp-cd` | Japan CD | `ArcExe.exe` |
| `rotp` | Romance of the Package | `ArcExe.exe` |
| `jewel` | Korean Jewel Case | `ArcExe.exe` |
| `china` | China | `ArcExe.exe` |
| `limited` | Korean Limited Edition | `ArcExe.exe` |
| `beta` | Korean Beta | `ArcturusDx.exe` |
| `trial1999` | Korean Trial | `ArcturusDx.exe` |
| `e3` | E3 2001 English demo | `ArcExe.exe` |

### Launcher executables
| Target | Release | Output |
| --- | --- | --- |
| `jp-dvd-launcher` | Japan DVD | `Arcturus.exe`, `lan_dvd.exe` |
| `jp-cd-launcher` | Japan CD | `Arcturus.exe`, `lan_cd.exe` |
| `rotp-launcher` | Romance of the Package | `Arcturus.exe` |
| `jewel-launcher` | Korean Jewel Case | `arcturus.exe` |
| `china-launcher` | China | `Arcturus.exe` |
| `limited-launcher` | Korean Limited Edition | `arcturus.exe` |
| `beta-setup` | Korean Beta | `SetUp.exe` |
| `e3-launcher` | E3 2001 English demo | `Launcher.exe` |

Building an edition (e.g. `jp-dvd`) builds both its game executable and its launcher into `output/<edition>/`. Use `<edition>-game` or `<edition>-launcher` (`beta-setup` for Korean Beta) to build only one part.

## Building

Put your game executables (where required for resource extraction) and Visual C++ 6.0 / DirectX SDK files anywhere under `prerequisites/` (see [prerequisites/README.md](prerequisites/README.md)), or mount the discs/ISOs so the build kit can copy what it needs.

### Windows
```bat
BUILD.bat                  :: interactive menu
BUILD.bat jp-dvd           :: build Japan DVD (game + launcher)
BUILD.bat all              :: build every edition whose prerequisites are present
```

### Linux (Wine)
Requires `wine` and standard coreutils. Uses a private Wine prefix in `build/wineprefix`.
```sh
./build.sh status          # show which editions are ready or missing files
./build.sh jp-dvd          # build Japan DVD (game + launcher)
./build.sh --no-scan all   # build all ready editions without scanning mounted media
```

Built executables are written to `output/<edition>/`, and a build summary is saved to `RESULTS.txt`.
