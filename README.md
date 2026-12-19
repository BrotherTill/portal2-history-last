# History Last

[![Latest release](https://img.shields.io/github/v/release/BrotherTill/portal2-history-last)](https://github.com/BrotherTill/portal2-history-last/releases/latest)

**Get into Portal 2 Community Test Chambers sooner.** If Quick Play sits on “Retrieving Quick Play list” or times out when you first start the game, hundreds of lookups for old chambers might be ahead of you.

[**Download the plugin**](https://github.com/BrotherTill/portal2-history-last/releases/latest/download/history-last.zip) · [Try the queue demo](https://brothertill.github.io/portal2-history-last/) · [Report a problem](https://github.com/BrotherTill/portal2-history-last/issues)

## What changes

Portal 2 can look up details about every chamber in your history, even when the map files are already on disk. History Last lets the active lookup finish and moves pending history requests behind other Workshop metadata requests. Both groups keep their original order.

In one single-player test with more than 200 lookups still waiting, the selected chamber was the next lookup processed. Top Rated reached the loading screen in about four seconds with a cached map. That's one observation, not a benchmark. Steam outages, map downloads and slow connections can still cause delays.

The plugin does not change your history limit, clear played maps, alter subscriptions, cast votes or replace Valve files. It won't fix repeated maps caused by a history limit that's too small. Valve [documents the history setting here](https://store.steampowered.com/oldnews/63177).

## Install

Designed for the **32-bit Windows game**. The plugin has been tested in Portal 2 single-player on Linux through Proton (Steam build 27196539). Native Windows and co-op are unverified. Native Linux and macOS binaries are unsupported.

1. Quit Portal 2. Download [history-last.zip](https://github.com/BrotherTill/portal2-history-last/releases/latest/download/history-last.zip) from the release. GitHub's automatic source archives do not include a compiled DLL.
2. In Steam, right-click **Portal 2 → Manage → Browse local files**.
3. Unpack the ZIP and copy only the DLL and the `portal2` folder into the folder containing `portal2.exe`. Merge folders and keep other add-ons in place. Check these two paths.

```text
Portal 2/
├── historylast.dll
└── portal2/
    └── addons/
        └── historylast.vdf
```

4. Start the game normally. Choose **Community Test Chambers → Play Single Player Chambers → Quick Play**. No console command or launch option is needed.

**Update** by closing the game and replacing these two files. **Uninstall** by closing the game and deleting only these two files.

## Troubleshooting

- If nothing changes, check for an extra folder around the extracted files. On Linux, check that Steam is running the Windows version through Proton.
- If the game crashes or an update breaks compatibility, remove the two files and retest. This is an unofficial native plugin that depends on internal game structures. It skips activation when its layout checks fail, but those checks cannot guarantee compatibility.
- For a reproducible problem, include your Steam build, OS, Proton version if applicable, other add-ons, and the menu steps. A short excerpt from `portal2/workshop_log.txt` around “Added query” and “Querying for details” helps. Redact personal information before posting.

## Build and test

On Linux, install Bash, Python 3, a native C++17 compiler (`g++`) and the 32-bit MinGW-w64 cross-compiler (`i686-w64-mingw32-g++`). Run from the repository root.

```sh
./build
(cd dist && sha256sum -c history-last.zip.sha256)
```

The build runs the native ordering tests and synthetic layout tests, then creates the release ZIP and checksum in `dist/`. Steam and game files aren't required. To check a local Windows client, install Python's `pefile` package and run the optional command below. The Wine test uses a fresh temporary prefix.

An optional [GitHub Actions workflow](ci/build.yml) is included for maintainers. To enable it, place it in `.github/workflows/build.yml`.

```sh
./build --client "/path/to/Portal 2/portal2/bin/client.dll"
./smoke
```

### How it works

The retail [Source plugin loader](https://sar.portal2.sr/) loads the DLL via a VDF. [Layout discovery](layout.hpp) checks the history and single-player Quick Play request types, their common queue and the expected insertion logic. A [game-thread timer](plugin.cpp) checks pending work roughly every 25 ms. [Stable partitioning](order.hpp) changes only the pending pointer order. In-flight requests stay in place. The plugin skips inconsistent queues and those larger than 4,096 entries. It makes no network requests.

Independent community project, unaffiliated with Valve. Portal 2 and Steam belong to Valve.

## License

Copyright © 2026 BrotherTill. History Last is free software licensed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`). It comes without warranty. This license also applies to the original v1.2.0 release.

The release ZIP includes the license and corresponding source in `History-Last-source/`. Only the DLL and VDF are needed to play.
