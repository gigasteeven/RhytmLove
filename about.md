# Rhythm Love

**Rhythm Love** turns any Geometry Dash level into a rhythm game. Load an input macro
(a `.gdr` replay or a `.gdr.json` / `.json` macro) and the mod draws minimalist **tap lines**
that scroll toward a judgment line exactly where you are supposed to click, perfectly synced
to the game's physics.

## Features

- **Frame-perfect sync** — lines are driven by the level's physics time, so they stay locked
  to the gameplay even with **Click Between Frames (CBF)** installed.
- **Timing feedback** — every tap shows how many milliseconds you were off, or a clean
  **"In"** when you nail the window.
- **Fully customizable** — colors, opacity, width, height, approach time, judgment line
  position, and text scale.
- **Per-gamemode control** — hide lines in gamemodes that are held rather than tapped.
  Ship and Wave are hidden by default.
- **Dual support** — draws separate lines for player 1 and player 2.

## How to use

1. Open the mod settings and use the **Rhythm Love** button in the pause menu, or drop your
   macro files into the mod's config folder.
2. Supported formats: `.gdr` (binary GD Replay Format) and `.gdr.json` / `.json` macros.
3. Select a macro and start playing — the lines will appear as you approach each input.

Tune the **Frame Offset** setting if a specific macro feels slightly ahead or behind.
