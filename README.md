# History Last · Faster community maps for Portal 2

**Community maps taking forever to load?** Congrats, you’re a certified Portal 2 enjoyer.

Play enough chambers and Portal 2 can spend so long checking your history that it times out before it gets to the map you picked. **History Last puts your next map first** and lets the game catch up on your history in the background. You keep your played maps and subscriptions.

[**Download History Last**](https://github.com/BrotherTill/portal2-history-last/releases/latest/download/history-last.zip) · [Website](https://brothertill.github.io/portal2-history-last/) · [Report a problem](https://github.com/BrotherTill/portal2-history-last/issues)

## Install

1. Close Portal 2 and unzip the download.
2. In your Steam library, right-click **Portal 2 → Manage → Browse local files**.
3. Copy `historylast.dll` next to `portal2.exe`. Put `historylast.vdf` in `portal2/addons/` inside the same game folder. Create `addons` if needed.
4. Launch Portal 2 and play **Community Test Chambers** as usual. The mod starts automatically.

To uninstall, close the game and delete those two files. To update, replace them with the new versions.

**Compatibility** · Made for the 32-bit Windows version of Portal 2. Tested in single-player on Linux via Proton. Native Windows and co-op are untested. Native Linux and macOS builds aren’t supported.

**Getting the same chambers over and over?** If you’ve hit Portal 2’s history limit, [try this player’s fix on Steam](https://steamcommunity.com/app/620/discussions/0/3811784380788186928/).

<details>
<summary>Troubleshooting</summary>

If maps still time out, check that the two files are in the right folders. On Linux, make sure Steam is running the Windows game through Proton. The mod can’t speed up large downloads or fix Steam outages.

If an update causes problems, remove the two files and try again. When reporting a problem, include your game version, operating system, other add-ons and steps to reproduce it. Please remove personal information from log excerpts.

</details>

<details>
<summary>How it works, building and testing</summary>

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

</details>

[GPLv3 only](LICENSE) · © 2026 BrotherTill · Independent community project, unaffiliated with Valve.
