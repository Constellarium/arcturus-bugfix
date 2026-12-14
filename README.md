# Arcturus: The Curse and Loss of Divinity

This is a WIP decompilation of *Arcturus: The Curse and Loss of Divinity*. The goal is C++ source that the original Visual C++ 6.0 toolchain compiles back into the retail executables, byte for byte, for every known release.
This repository does not ship with any assets from either the game or its executables. Your own copy of the game is required for the build.

## Builds
The main build is the Japanese DVD release (`jp-dvd` + `jp-dvd-launcher`) and is the primary target for byte-matching.

| Target | Description | Build date (UTC) | SHA-1 | Code match | Binary match |
| --- | --- | --- | --- | --- | --- |
| `jp-dvd` | Japan DVD | 2003-05-09 15:39:11 | Retail: `264716237b3734e687dfab67a06a15cb3df50c25`<br>Current: `f4d7f5aef91915ffef8bf3b492d30690722beb49` | 100.00% (7286/7286) | 99.57% (2320998/2331006) |
| `jp-dvd-launcher` | Japan DVD launcher, `Arcturus.exe` | 2003-05-08 13:26:21 | Retail: `b8a8c08c0deba9bd43e4a226c66de90e75af16eb`<br>Current: `b8a8c08c0deba9bd43e4a226c66de90e75af16eb` | 100.00% (83/83) | 100.00% (588698/588698) |
| `jp-cd` | Japan CD | 2003-05-10 09:25:00 | Retail: `3ef56144decb2b3e8f5e33a5576ace0192d38d29`<br>Current: `da882191ab14dd704e5b590290ee2505c4942300` | 100.00% (7286/7286) | 99.58% (2321288/2331006) |
| `rotp` | Romance of the Package | 2004-12-10 09:23:03 | Retail: `4ebbdffaf9d6ef435048d275d4bb648a0419abd5`<br>Current: `d9ba61573980e90d0cabd58e0242c0a6ae6ff618` | 100.00% (7231/7231) | 99.60% (2250240/2259232) |
| `jewel` | Korean Jewel Case | 2001-08-09 01:05:16 | Retail: `af7e139f859762883876304e2454e4c51a8c3396`<br>Current: `9f2ace92ab2d1ed8530a01e656f12923cca77c08` | 96.64% (7563/7826) | 98.61% (1906117/1933060) |
| `china` | China | 2002-12-31 02:01:49 | Retail: `43857618e4c0c3f738fc27744b264d7e6217279d`<br>Current: `84e710a2c4f1c70c47c3a9a959b949a3b3399b30` | 100.00% (7938/7938) | 99.55% (2283918/2294160) |
| `limited` | Korean Limited Edition | 2001-01-27 05:33:37 | Retail: `90aee30bb85ca89c1f43bae8743aed9a26f67553`<br>Current: `4de2fc5c6fba8e341386b086074d43af704ceb8e` | 96.63% (7538/7801) | 98.62% (1902917/1929492) |
| `beta` | Korean Beta | 2000-02-05 20:44:26 | Retail: `a6107ea954ddbe8251eac651dc89f7f805aaea9e`<br>Current: `af7aa24299cfc71780c6f3fc433c1cb00d0fcf02` | 52.31% (680/1300) | 59.04% (325455/551236) |
| `trial1999` | Korean Trial | 1999-12-09 22:35:40 | Retail: `34effab64b3107ad5b9907c0d11d604abc94ea91`<br>Current: `5d218bbae3f686573ed444c38c80f6c3f99357eb` | 40.39% (460/1139) | 33.55% (178061/530792) |
| `e3` | E3 2001 English demo | 2001-04-18 11:30:02 | Retail: `2ea26998a512471af81ad61d7e8907b12bf1cc6e`<br>Current: `7e14cbdbd45265aa3410d2c5379fdd10249beeca` | 96.60% (7578/7845) | 98.84% (1911866/1934228) |

The launcher target also builds `lan_dvd.exe`, byte-identical too. It is the launcher program (`Arcturus.exe`) without its assets (images, etc.), so it cannot run on its own.
If you have an executable that is reported as unknown, please get in touch right away on the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ).

## Prerequisites

- Windows, or Linux with Wine. (Tested on Windows 10, on Fedora 45 with Wine 11.23 (Staging) and on Debian 13 with Wine 10.0.)
- Your own copies of the game executables, Visual C++ 6.0 and the SDKs. Full list in [`prerequisites/toolchain/README.md`](prerequisites/toolchain/README.md).

> [!WARNING]
> Do not install Visual C++ 6.0 itself. This can break your system. The build only requires you to have the files in `prerequisites/`.

## Building

1. **Add your files.** Copy your game executables and your Visual C++ 6.0 and SDK folders into `prerequisites/`, in any layout. The build identifies each file by SHA-1 and sorts it. Mounted discs and ISOs are searched for anything still missing, read-only. Each folder's `README.md` lists what belongs there.
2. **Build.**
   - **Windows:** run `BUILD.bat` and press a target's key, or `A` for all. The menu shows what each target still lacks.
   - **Linux:** run `./build.sh status`, then `./build.sh <target>` or `./build.sh all`. It uses its own Wine prefix in `build/`.

The executables are written to `output/<target>/`. A table of built against retail SHA-1s is printed and saved to `RESULTS.txt`.


<details>
<summary>More options</summary>

| Option | Windows | Linux |
| --- | --- | --- |
| Search another folder for files | `BUILD.bat jp-dvd D:\folder` | `./build.sh --from /folder jp-dvd` |
| Don't search mounted discs | | `./build.sh --no-scan jp-dvd` |
| Pick a version, when several are present | `NMAKE limited VERSION=2` | `./build.sh --version 2 limited` |
| Build one part of the Japan DVD | `BUILD.bat jp-dvd-game`, `jp-dvd-launcher` | same |
| Show what would be built | `set ARCKIT_DRYRUN=1` | |
| Also search other fixed drives | `set ARCKIT_SCAN_ALL_DRIVES=1` | |

`BUILD.bat` and `build.sh` both run the `Makefile` with the Visual C++ 6.0 `NMAKE.EXE`, which can also be run directly. Each target's compile and link commands are in `tools/make/<target>.mak`.

The build maps the repository and the toolchain to two drive letters (normally `X:` and `T:`) and runs each command in a clean environment, because the old compiler's output can change with path lengths and environment variables.

</details>

<details>
<summary>Troubleshooting</summary>

- **"no usable VC6 compiler":** `prerequisites/` needs `CL.EXE`, `C1XX.DLL` and `C2.DLL` from `VC98\BIN`, plus `LINK.EXE`, `MSPDB60.DLL` and `VC98\LIB`.
- **Drive letter errors:** free a letter between `G:` and `Y:`. Run `subst` to see which are mapped.
- **Locked files:** antivirus software can lock files briefly. The build retries.

</details>

## AI Disclosure
This decompilation project has utilized a combination of various Grok and Claude models.

## FAQ

**"Vibeslop?"**\
In short: **No**, I don't think so.\
Firstly, this is a decompilation project with the aim of **byte-identical** output.\
As long as you don't do things like inline ASM or emits, if you have code match, **it is a match**.\
The goal set from the start was to have no cheats of the sort. Comments have also been smoothed over.\
Naming all symbols accurately is also a goal, wherever possible without disturbing the matching.\
Decompiling is also where AI is a very apt tool, because it is a mundane and repetitive task.\
With all this in mind, please understand that complaints about LLM usage will be discarded.

**Why Visual C++ 6.0?**\
I have the same question, honestly. Why did you subject mankind to this compiler, Microsoft?\
It is part of the toolchain that was used, unfortunately.

**Does the build script work with code changes?**\
Yes. Your executable copy is only needed for the assets.

**Where is the git history?**\
The repository was tainted at some point. Forgot how git worked, my bad.\
At least you don't have to look at the earliest struggles, and overly verbose LLM code comments.

## Contributing

All contributions are welcome. There is no contribution policy currently, but PRs will be reviewed.\
Discussion will happen on the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ) for the most part.
