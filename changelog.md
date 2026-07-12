# RhythmLove — Changelog & Handoff Context

> This document is written for another AI/developer picking up this project. It captures
> the full state, architecture, key API facts that were verified, and gotchas, so you do
> not have to re-research the Geode/GD internals.

---

## What this project is

A **Geometry Dash 2.2081** mod built on the **Geode SDK 5.7.1** (C++). It turns a level into
a rhythm-game overlay: it reads an input **macro** (`.gdr` binary or `.json`) and draws
minimal vertical **tap-lines** that approach a fixed **judgment line**. When the player taps,
it shows the **timing deviation in milliseconds** (or `In` when the tap lands inside the
timing window).

- Repo: `gigasteeven/RhytmLove`
- Working branch: `geometry-dash-mod` (base branch: `main`)
- Mod ID: `gigasteeven.rhythmlove`
- Target platform: **Windows only** (per user decision — fastest/most reliable CI).

---

## Current status (v1.0.0)

- **Feature-complete first version. CI build is GREEN.**
- GitHub Actions run built successfully and produced artifact `RhythmLove-Windows`
  (~300 KB, contains the compiled `.geode`). Run id at time of writing: `29187101101`.
- Nothing is known-broken. No in-game runtime testing has been done (we cannot run GD in CI),
  only a successful compile + package.

---

## Repository layout

```
mod.json                 # Geode metadata + ALL settings definitions
CMakeLists.txt           # Build config; links geode-sdk, includes src/gdr (header-only)
about.md                 # Mod store description
logo.png                 # Icon (1024x1024; Geode CLI auto-resizes to 336x336)
README.md                # Human-facing readme
.github/workflows/build.yml   # Windows-only CI using geode-sdk/build-geode-mod@main
src/
  main.cpp               # $modify hooks (PlayLayer, GJBaseGameLayer, PauseLayer)
  Manager.hpp/.cpp       # Singleton: loads/parses macros, exposes tap events + settings cache
  RhythmNode.hpp/.cpp    # CCNode overlay: draws lines + timing text, owns per-frame logic
  MacroPopup.hpp/.cpp    # geode::Popup subclass: macro picker UI (from pause menu)
  gdr/
    gdr.hpp              # VENDORED GDReplayFormat (header-only). Do NOT edit.
    binarystream.hpp     # VENDORED dependency of gdr.hpp. Do NOT edit.
```

---

## Architecture / data flow

1. **Manager** (singleton) loads a macro file from the mod's config dir. It parses:
   - Binary `.gdr` via the vendored `gdr::Replay` API.
   - `.json` via `matjson`.
   It produces a flat, sorted list of tap events: `{ double time (seconds), int button,
   bool player1, bool down }`.
2. **RhythmNode** is added to the `PlayLayer` on init. Every `postUpdate` it reads the
   authoritative physics time and positions/draws upcoming tap-lines.
3. **Input** is captured via the `GJBaseGameLayer::handleButton` hook, which reports the
   player's actual tap time to the RhythmNode for deviation calc.
4. **PauseLayer** hook adds a "Rhythm" button that opens **MacroPopup** to load/refresh/clear
   the macro and open the config folder.

---

## CRITICAL verified API facts (do not re-derive; these were confirmed against bindings v2.2081 / Geode v5.7.1)

### Timing / sync (the whole point of the mod)
- Authoritative physics time = **`GJBaseGameLayer::m_gameState.m_levelTime`** (a `double`,
  seconds). `m_gameState` is a `GJGameState` value member; `m_levelTime` lives on `GJGameState`.
- Using `m_levelTime` (NOT wall-clock / `dtSlow`) is what makes it **CBF (Click Between Frames)
  safe** and framerate-independent. Keep it this way.
- Hook point for per-frame updates: **`PlayLayer::postUpdate(float)`** (runs after physics).
- Input hook: **`GJBaseGameLayer::handleButton(bool down, int button, bool isPlayer1)`**.

### Player / gamemode flags (on `PlayerObject`, all `bool`)
`m_isShip`, `m_isBird` (UFO), `m_isDart` (wave), `m_isBall`, `m_isRobot`, `m_isSpider`,
`m_isSwing`. Access active player via `PlayLayer::m_player1` / `m_player2`
(both `PlayerObject*`). These drive the "Hide In Gamemode" settings.

### Hooks used (via `$modify`)
- `PlayLayer::init` → attach RhythmNode, reset state.
- `PlayLayer::resetLevel` → reset timing/consumed-events state.
- `PlayLayer::postUpdate` → per-frame overlay update.
- `GJBaseGameLayer::handleButton` → record player taps.
- `PauseLayer::customSetup` → add the "Rhythm" button.

### Safe-cast gotcha
In the `handleButton` hook, compare the stored `PlayLayer*` to `this` by **upcasting the
PlayLayer to `GJBaseGameLayer*`** (always safe). Do NOT downcast `this` to `PlayLayer*`
(GJBaseGameLayer can be an editor layer, not a PlayLayer).

### Geode UI / util APIs (v5.7.1)
- **`geode::Popup`** (non-templated base in `Geode/ui/Popup.hpp`): subclass, call the
  protected `initAnchored(w, h, ...)`, build UI onto `m_mainLayer`. `MacroPopup` follows this.
- `ScrollLayer`, `ButtonSprite::create`, `CCMenuItemSpriteExtra::create` — standard usage.
- **`geode::utils::file::openFolder(path)`** opens the config dir in Explorer.
- We deliberately **avoided the new `arc::Future`-based `file::pick` API** in 5.7.1 to keep
  compilation robust. Macro loading is folder-based (drop files in the config dir, pick from
  a list). If you want a native file dialog later, wire up `file::pick` carefully.
- Settings read via **`Mod::get()->getSettingValue<T>("key")`**. `rgb` settings map to
  **`cocos2d::ccColor3B`**. `float`/`bool`/`int`/`string` map to the obvious C++ types.

### matjson (v3.3.0, `geode-sdk/json`)
- Parse with `matjson::Value::parse(...)` (returns a `Result`).
- Access: `.contains(key)`, `.asDouble()/.asInt()/.asBool()/.asString()/.asArray()`
  (each returns a `Result`, unwrap safely), array iteration over `.asArray().unwrap()`.

### GDR format (vendored `src/gdr/gdr.hpp`, from `maxnut/GDReplayFormat` branch `gdr2`)
- Header-only. `gdr::Replay<>` with `importData(bytes)` and an `.inputs` vector of frames.
- Each input has: frame/time, button, `player2` flag, `down` flag. The Manager converts
  frame → seconds using the replay's tps/fps where needed.
- **Do not edit the vendored headers**; treat as third-party.

---

## Settings (defined in `mod.json`) — keys the code reads

General: `enabled`, `show-timing-text`, `timing-text-mode`
(`"Deviation + In" | "Deviation (ms)" | "In / Miss only"`), `perfect-text`,
`judgment-window` (ms).

Appearance: `approach-time` (s), `line-color` (rgb), `release-color` (rgb),
`line-opacity`, `line-width`, `line-height`, `show-judgment-line`, `judgment-line-color`,
`judgment-position`, `text-color`, `text-scale`.

Hide In Gamemodes: `hide-ship` (**default true**), `hide-wave` (**default true**),
`hide-ufo`, `hide-ball`, `hide-robot`, `hide-spider`, `hide-swing` (all default false).
> Per the user's request, lines are hidden by default in **Ship** and **Wave**.

Sync & Advanced: `frame-offset` (int, -30..30), `include-p2`, `show-releases`,
`cbf-compensation`.

If you add/rename a setting, update BOTH `mod.json` and the corresponding
`getSettingValue<T>("...")` call (Manager/RhythmNode).

---

## CI / build

- `.github/workflows/build.yml` uses **`geode-sdk/build-geode-mod@main`** with the SDK
  version taken from `mod.json` (`sdk: given` default) and builds **Windows only**.
- Trigger: push to the branch / manual dispatch. Output: uploaded artifact containing
  `gigasteeven.rhythmlove.geode`.
- To watch a run: `gh run list --branch geometry-dash-mod` then `gh run view <id>`.
- Geode Windows builds take a few minutes (SDK download + CMake configure + MSVC compile).

---

## How to iterate (playbook for the next AI)

1. Make code changes with Edit/Write.
2. `git add -A && git commit && git push origin geometry-dash-mod`.
3. Poll `gh run list --branch geometry-dash-mod --limit 1` until `completed/success`.
4. If it fails: `gh run view <id> --log-failed` to read the compiler errors. Most failures
   will be binding field-name mismatches — re-verify against
   `geode-sdk/bindings` file `bindings/2.2081/GeometryDash.bro`.
5. Download the `.geode` from the run artifacts for manual in-game testing.

### Common failure modes to check first
- Wrong member/method name for the GD version → check the 2.2081 `.bro` bindings.
- New Geode 5.x API signatures (esp. `file::pick`, settings) → check headers at
  `raw.githubusercontent.com/geode-sdk/geode/v5.7.1/loader/include/Geode/...`.
- matjson `Result` unwrapping (don't call `.asX()` and ignore the Result).

---

## Known limitations / TODO ideas

- No native file-open dialog (folder-based macro selection). Could adopt `file::pick`.
- Windows-only. To add platforms, extend the CI matrix and re-verify per-platform.
- No in-game runtime verification has been performed (CI can't run GD).
- Timing text style options exist but visual polish (colors/animation) could be expanded.
- Could add per-macro persistence of which file was last loaded.
