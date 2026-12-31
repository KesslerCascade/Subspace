# Subspace

Subspace is a run tracker and quality-of-life mod for [FTL: Faster Than Light](https://subsetgames.com/ftl.html). It records your runs and takes the tedium out of playing them, without changing FTL's files.

**[Website and download](https://kesslercascade.github.io/Subspace/)** · [All releases](https://github.com/KesslerCascade/Subspace/releases) · [Report a problem](https://github.com/KesslerCascade/Subspace/issues)

![The main window after a victory with the Kestrel A: statistics of the run, scrap by sector, and what became of every item](site/window.png)

It needs FTL 1.6.3 or later on Windows, or FTL 1.6.12 or 1.6.13 for Linux on 64-bit Linux.

## What does it do?

* **Keep track of runs:** scrap, hull damage, stores, items, systems, and crew, sector by sector, with a summary image to share. A combat log can record every shot. Sort runs into categories, add notes, and back up your profile and runs or sync them between computers.
* **Less tedium:** speed up time, train weapons without depowering them by hand, see hull as numbers, and take screenshots automatically.
* **Play it your way:** seeded runs, practicing a single fight, a copy of the save at each beacon, and Slipstream mods without modding your game.

## What is the design philosophy?

* Be as vanilla as possible by default. There should be NO gameplay-affecting changes.
* Only features which the user turns on are enabled. No surprises.
* Be as clear and configurable as reasonably possible.
* Compatible with every version of the game from 1.6.3 on.
* Isolate changes to the game itself to keep them at a minimum. Anything complex goes in a separate process so as not to risk game stability.

## Building

[Architecture](docs/Architecture.md) explains how the two programs work together, and the [localization guide](docs/Localization.md) how to translate Subspace. Translating doesn't need a build.

### Windows

You need Visual Studio with the C++ tools, which include CMake and Ninja. There are two programs: `subspace.exe`, the main one, and `subspacegame.exe`, which runs FTL and is always 32-bit.

In an "x86 Native Tools Command Prompt":

```
cd game
cmake --preset game-win32
cmake --build --preset game-debug
```

In an "x64 Native Tools Command Prompt":

```
cd subspace
cmake --preset subspace-win64
cmake --build --preset subspace-win64-debug
```

Then run `build\subspace-win64\Debug\subspace.exe`. It finds the game program and the files in `data` by itself.

To build both from one Visual Studio Code window, open `.vscode/Subspace-All.code-workspace`. It needs the C/C++ and CMake Tools (1.24 or newer) extensions, and no command prompt. Choose a configure and a build preset once for each of the two projects: `game-win32` with Game (Debug), and `subspace-win64`. **CMake: Build All Projects** then builds both, and "Subspace + Game" debugs them together.

### Linux

You need GCC, CMake, Ninja, and the development files of GTK 4.14 or newer (`libgtk-4-dev` on Debian and Ubuntu), all for x86-64. FTL loads its part of Subspace, `libsubspacegame.so`, as a library.

```
cd game
cmake --preset game-linux
cmake --build --preset game-linux-debug
cd ../subspace
cmake --preset subspace-linux
cmake --build --preset subspace-linux-debug
```

Then run `build/subspace-linux/Debug/subspace`.

The AppImage is built in a container that has its own GTK, so that it runs on older distributions too. In the root of the repository:

```
docker build -t subspace-linux installer/linux
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD:/src" subspace-linux /src/installer/linux/package.py
```

It ends up in `build/appimage`.

## License

Subspace is free software under the [GNU General Public License, version 3](COPYING). The libraries in `lib` have their own licenses. See also the [privacy policy](https://kesslercascade.github.io/Subspace/privacy.html) and the [code signing policy](https://kesslercascade.github.io/Subspace/code-signing.html).

Subspace is not affiliated with Subset Games.
