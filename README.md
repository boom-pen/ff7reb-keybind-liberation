# Keybind Liberation

A small UE4SS mod for FINAL FANTASY VII REBIRTH (PC) that lets you assign **Tab** in the keyboard settings. The game
normally refuses it.

Enter and the arrow keys are still refused, because the menus need them.

## Install

You need a working [UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) install for the game. Copy the `KeybindLiberation`
folder into:

```
FINAL FANTASY VII REBIRTH/End/Binaries/Win64/ue4ss/Mods/
```

Start the game, open the keyboard settings and bind something to Tab.

If it does not work, look at `KeybindLiberation.log` in the mod's folder. It says whether the change was made. If there
is no log, UE4SS did not load the mod.

## Uninstall

Bind the action to another key first, because the game saves your key settings itself. Then delete the
`KeybindLiberation` folder.

## How it works

While the key settings wait for a key, the game checks it against a hardcoded list of refused keys. The mod finds that
check in memory by its byte pattern and replaces the two-byte jump for Tab with NOPs. If the pattern is not found
exactly once, for example after a game update, the mod changes nothing. The game's files are never modified.

Made for the Steam version 1.005. Details are in the comments in `src/main.cpp`.

## Build

Needs `clang`, `lld` and `llvm`. No Windows SDK or UE4SS source is needed.

```
./build.sh
```

The result is `dist/KeybindLiberation/`.
