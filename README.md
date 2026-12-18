# Arcturus: The Curse and Loss of Divinity

This is a WIP decompilation of *Arcturus: The Curse and Loss of Divinity*. The goal is C++ source that the original Visual C++ 6.0 toolchain compiles back into the retail executables, byte for byte, for every known release.
This repository does not ship with any assets from either the game or its executables. Your own copy of the game is required for the build.

## Builds
The main build is the Japanese DVD release (`jp-dvd` + `jp-dvd-launcher`) and is the primary target for byte-matching.

### Game executables
| Target | Release | Code match | Binary match |
| --- | --- | --- | --- |
| `jp-dvd` | Japan DVD | 100.00% (7286/7286) | 99.57% (2320998/2331006) |
| `jp-cd` | Japan CD | 100.00% (7286/7286) | 99.58% (2321288/2331006) |
| `rotp` | Romance of the Package | 100.00% (7231/7231) | 99.60% (2250240/2259232) |
| `jewel` | Korean Jewel Case | 96.64% (7563/7826) | 98.61% (1906117/1933060) |
| `china` | China | 100.00% (7938/7938) | 99.55% (2283918/2294160) |
| `limited` | Korean Limited Edition | 96.63% (7538/7801) | 98.62% (1902917/1929492) |
| `beta` | Korean Beta | 52.31% (680/1300) | 59.04% (325455/551236) |
| `trial1999` | Korean Trial | 40.39% (460/1139) | 33.55% (178061/530792) |
| `e3` | E3 2001 English demo | 96.60% (7578/7845) | 98.84% (1911866/1934228) |

<details>
<summary>Build dates and SHA-1 hashes (games)</summary>

<ul>
<li><code>jp-dvd</code> (2003-05-09 15:39:11 UTC)<br>Retail <code>264716237b3734e687dfab67a06a15cb3df50c25</code> · Current <code>f4d7f5aef91915ffef8bf3b492d30690722beb49</code></li>
<li><code>jp-cd</code> (2003-05-10 09:25:00 UTC)<br>Retail <code>3ef56144decb2b3e8f5e33a5576ace0192d38d29</code> · Current <code>da882191ab14dd704e5b590290ee2505c4942300</code></li>
<li><code>rotp</code> (2004-12-10 09:23:03 UTC)<br>Retail <code>4ebbdffaf9d6ef435048d275d4bb648a0419abd5</code> · Current <code>d9ba61573980e90d0cabd58e0242c0a6ae6ff618</code></li>
<li><code>jewel</code> (2001-08-09 01:05:16 UTC)<br>Retail <code>af7e139f859762883876304e2454e4c51a8c3396</code> · Current <code>9f2ace92ab2d1ed8530a01e656f12923cca77c08</code></li>
<li><code>china</code> (2002-12-31 02:01:49 UTC)<br>Retail <code>43857618e4c0c3f738fc27744b264d7e6217279d</code> · Current <code>84e710a2c4f1c70c47c3a9a959b949a3b3399b30</code></li>
<li><code>limited</code> (2001-01-27 05:33:37 UTC)<br>Retail <code>90aee30bb85ca89c1f43bae8743aed9a26f67553</code> · Current <code>4de2fc5c6fba8e341386b086074d43af704ceb8e</code></li>
<li><code>beta</code> (2000-02-05 20:44:26 UTC)<br>Retail <code>a6107ea954ddbe8251eac651dc89f7f805aaea9e</code> · Current <code>9b7cdc5f106d01b1ac1192af2791b88ac69b0982</code></li>
<li><code>trial1999</code> (1999-12-09 22:35:40 UTC)<br>Retail <code>34effab64b3107ad5b9907c0d11d604abc94ea91</code> · Current <code>a6f5cd3a7fe0822524f2e08dd21a9d64b3048e27</code></li>
<li><code>e3</code> (2001-04-18 11:30:02 UTC)<br>Retail <code>2ea26998a512471af81ad61d7e8907b12bf1cc6e</code> · Current <code>7e14cbdbd45265aa3410d2c5379fdd10249beeca</code></li>
</ul>

</details>

### Launcher executables
| Target | Release | Code match | Binary match |
| --- | --- | --- | --- |
| `jp-dvd-launcher` | Japan DVD (`Arcturus.exe`) | 100.00% (83/83) | 100.00% (588698/588698) |
| `jp-cd-launcher` | Japan CD (`Arcturus.exe`) | 100.00% (83/83) | 100.00% (588697/588697) |
| `rotp-launcher` | Romance of the Package (`Arcturus.exe`) | 98.70% (76/77) | 99.89% (642599/643284) |
| `jewel-launcher` | Korean Jewel Case (`arcturus.exe`) | 98.70% (76/77) | 99.997% (469292/469305) |
| `china-launcher` | China (`Arcturus.exe`) | 98.70% (76/77) | 99.98% (81907/81920) |
| `limited-launcher` | Korean Limited Edition (`arcturus.exe`) | 98.70% (76/77) | 99.997% (469289/469302) |
| `beta-setup` | Korean Beta (`SetUp.exe`) | 100.00% (63/63) | 100.00% (139264/139264) |
| `e3-launcher` | E3 2001 English demo (`Launcher.exe`) | 100.00% (82/82) | 100.00% (81920/81920) |

`jp-dvd-launcher` and `jp-cd-launcher` also build `lan_dvd.exe` and `lan_cd.exe` (the PE without packed assets), byte-identical too.
If you have an executable that is reported as unknown, please get in touch right away on the [Constellarium Discord Server](https://discord.gg/ScrfkqPYZZ).

<details>
<summary>Build dates and SHA-1 hashes (launchers)</summary>

<ul>
<li><code>jp-dvd-launcher</code> (2003-05-08 13:26:21 UTC)<br>Retail <code>b8a8c08c0deba9bd43e4a226c66de90e75af16eb</code> · <strong>byte-identical</strong></li>
<li><code>jp-cd-launcher</code> (2003-05-08 13:03:54 UTC)<br>Retail <code>f4516dc4d4db2f02455be3c95d5e2c4f8784372a</code> · <strong>byte-identical</strong></li>
<li><code>rotp-launcher</code> (2004-12-06 07:10:13 UTC)<br>Retail <code>59fa05b1309e8be555ce373b776d350634ce37ff</code> · Current <code>dcca1ee0dd85c174c59f91dd59ff82b06312f584</code></li>
<li><code>jewel-launcher</code> (2001-01-19 09:03:31 UTC)<br>Retail <code>bbed66b35da1c32d9e8680a3ac11f1b499180cbd</code> · Current <code>dad21510c475a36bea6b4ce0c8865a95a81e7d49</code></li>
<li><code>china-launcher</code> (2002-12-25 09:08:05 UTC)<br>Retail <code>2f2d45a6de5ca6d6abb30175744ee93af1fb9105</code> · Current <code>f7aed37c5eec211802de69c84ca8e13bcfa36021</code></li>
<li><code>limited-launcher</code> (2001-01-19 09:03:31 UTC)<br>Retail <code>1e4fea4a22543d6edf5c594d8dda1ab9c8fab3db</code> · Current <code>ceb21147efe0937c179c8bfbc709a6c33ef81201</code></li>
<li><code>beta-setup</code> (2000-02-05 17:46:12 UTC)<br>Retail <code>c4ba83956edf368254d0b7a89f750791b8da1140</code> · <strong>byte-identical</strong></li>
<li><code>e3-launcher</code> (2000-12-09 09:16:34 UTC)<br>Retail <code>b90bb30f7312247d87d90491c68041071b5bda5c</code> · <strong>byte-identical</strong></li>
</ul>

</details>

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
| Build one part of an edition | `BUILD.bat jp-dvd-game`, `jp-dvd-launcher`, `beta-setup`, ... | same |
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
