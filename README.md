# Rhythm Love

A [Geode](https://geode-sdk.org) mod for Geometry Dash (2.2081) that turns any level into a rhythm game.

Load an input macro (`.gdr` binary or `.json`) and Rhythm Love draws minimal, scrolling **tap-lines** that approach a fixed judgment line — press exactly when a line crosses it. Every tap you make shows its **timing deviation in milliseconds** (or just `In` when you nail the window).

## Features

- **Physics-accurate sync** — the overlay is driven by the game's physics clock (`m_gameState.m_levelTime`), so it stays locked to gameplay even with **Click Between Frames** installed and at any framerate.
- **Millisecond timing feedback** — see `+12 ms`, `-8 ms`, or `In` on every input.
- **Minimal, non-intrusive lines** — fully configurable color, width, height, and opacity so they never block gameplay.
- **Hide in gamemodes** — lines are hidden in **Ship** and **Wave** by default; toggle per gamemode (Ship, Wave, UFO, Ball, Robot, Spider, Swing).
- **Dual support** — draws player 2 tap-lines too.
- **In-game macro picker** — pause the level and hit the **Rhythm** button to load, refresh, or disable a macro.
- **Fine-tuning** — frame-offset nudge, adjustable timing window, approach time, and judgment position.

## Loading a macro

1. Pause a level and click **Rhythm**, then **Open Folder**.
2. Drop your `.gdr` or `.json` macro files into that folder.
3. Click **Refresh**, then select a macro. Your choice is remembered across sessions.

Supported formats:
- **GDReplayFormat** (`.gdr`) — the standard Geode replay/macro format.
- **JSON** (`.json` / `.gdr.json`) — flexible; the parser accepts common key names (`frame`/`time`, `button`, `player2`, `down`, and a `framerate`/`fps` field).

## Building

Builds automatically for Windows via GitHub Actions (`.github/workflows/build.yml`). The resulting `.geode` file is uploaded as a build artifact. To build locally, install the [Geode SDK & CLI](https://docs.geode-sdk.org) and run `geode build`.
