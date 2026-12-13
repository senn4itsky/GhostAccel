# GhostAccel

System-wide QuakeLive-style mouse acceleration, applied below the OS input stack so every game reads the modified movement — including games that use Raw Input and ignore Windows pointer settings entirely.

Built on the [Interception](http://www.oblita.com/interception.html) filter driver. A rebrand and continuation of [InterAccel](https://github.com/KovaaK/InterAccel) by povohat and KovaaK.

**Author:** dj · **Version:** 2.1 · **Licence:** GNU GPL v3

---

## Why a driver

Windows applies pointer acceleration above the point where games take raw input. Turn on "Enhance pointer precision" and a Raw Input game sees none of it; turn it off and you get a completely linear curve with no tunability in between.

GhostAccel sits in the mouse class filter stack instead. It reads movement counts before `mouclass` sees them, rescales them with the QuakeLive acceleration formula, and passes them on. The operating system — and therefore every application — receives already-accelerated counts. There is nothing for a game to bypass.

## What the curve does

Two stages:

| Mouse speed | Effective sensitivity |
|---|---|
| Slow tracking | Unchanged — your base `Sensitivity` |
| Increasing speed | Amplified by `Acceleration`, rising with `Power` |
| Past the cap | Clamped at `SensitivityCap` |

Slow aiming stays consistent. Fast flicks scale up. The ceiling keeps a whip across the pad from spinning you three times.

## Requirements

- Windows 10 or 11. x64 unless you genuinely have a 32-bit install.
- Administrator rights — installing a kernel driver, and running the engine.
- One reboot after driver installation.
- [Visual C++ 2015–2022 Redistributable](https://aka.ms/vs/17/releases/vc-redist.x64.exe) (x86 build for 32-bit systems). Most machines already have it.

## Install

Download `GhostAccel-2.1.zip` from [Releases](https://github.com/senn4itsky/GhostAccel/releases/latest), unblock it, and extract.

1. **Install the driver** — `1. driver\driver_install.bat`, right-click, *Run as administrator*. Accept UAC.
2. **Reboot.** The filter only binds at boot. Nothing works before this.
3. **Run the app** — open `2. application (64 bit)` and launch `START GhostAccel (as admin).bat`.

The launcher elevates and opens the control panel. The engine starts automatically and the current curve goes live within about a second.

Unblocking first (right-click the zip → *Properties* → *Unblock* → *OK*) suppresses the SmartScreen "unknown publisher" prompt, since the build is not code-signed.

Full step-by-step, including curve tuning and automatic profile setup, is in [`docs/INSTALL.txt`](docs/INSTALL.txt).

## Configuring

Start flat, then add acceleration:

1. Set `Acceleration = 0` and `SensitivityCap = 0`.
2. Tune `Sensitivity` until slow tracking feels right. Note the number.
3. Set `SensitivityCap` to roughly twice that `Sensitivity`.
4. Set `Acceleration = 0.02`. Flick across the pad. If it's tame, try `0.04`, then `0.06`. Stop when a full-pad flick overshoots by about one target width.
5. Leave `AngleSnapping = 0`. Non-zero locks movement to fixed angles and feels like the mouse is catching on rails.

*Preview Changes* redraws the graph without saving. *Save Changes* applies — it restarts the engine, live in about a second.

On the graph: horizontal axis is movement per update, vertical is effective sensitivity. A flat line means no acceleration. The knee is where acceleration begins. The flat top on the right is the cap.

### Settings reference

`settings.txt` holds fourteen values, read once by `ghostaccel.exe` at startup:

| Key | Meaning |
|---|---|
| `AccelMode` | `0` classic, `1` natural, `2` power |
| `Sensitivity` | Base multiplier applied to all movement |
| `Acceleration` | Curve strength. `0` disables acceleration entirely |
| `SensitivityCap` | Upper bound on effective sensitivity |
| `Offset` | Sensitivity floor before the curve engages |
| `Power` | Curve exponent. Higher is more aggressive at speed |
| `Pre-ScaleX` / `Pre-ScaleY` | Per-axis multiplier before acceleration |
| `Post-ScaleX` / `Post-ScaleY` | Per-axis multiplier after acceleration |
| `AngleAdjustment` | Rotates movement direction, in degrees |
| `AngleSnapping` | Snaps movement to fixed angle increments |
| `SpeedCap` | Movement magnitude ceiling per update |
| `FancyOutput` | `1` prints live values to the console. Costs latency — leave at `0` |

The GUI rewrites this file on every save. Hand edits are overwritten.

### Profiles

`Save As` writes a `.profile` into `Documents\GhostAccel\`. A profile is just those fourteen numbers, so it's portable.

To load one automatically when a game starts:

1. Save the profile.
2. Tick **Auto-Profile Switching** in the main window.
3. In the manager, **Add New Entry**, pick the `.profile`, type the executable name (`cs2.exe`).
4. Close the manager and answer **Yes** to save.

With no listed game running, `default.profile` is used. A `.profile` sitting in Documents is *not* registered — only entries in the trigger list count.

## Turning it off

Two independent switches:

- **Driver Enabled** checkbox, then *Save Changes* — stops the engine. Windows returns to unmodified input. The driver stays installed.
- **The X button** — closes the GUI and the engine together. Nothing stays resident.

Full removal: run `driver_uninstall.bat` as administrator, delete the folder, delete `Documents\GhostAccel`, reboot.

## Anti-cheat

This is a filter driver in the mouse class stack. It does not read or write game memory, does not inject DLLs, and makes no network connections — the engine binary imports only `KERNEL32`, `USER32`, `VCRUNTIME140`, the UCRT stubs, and `ghostinterception.dll`.

It does modify input at the driver level, before the game sees it. Some anti-cheat systems treat any third-party input filter as a violation on that basis alone, regardless of intent or implementation. Whitelisting is entirely at the game vendor's discretion.

Test on an account you can afford to lose. This is a hazard inherent to how the tool works, not something a code change can fix.

## Files

| File | Role |
|---|---|
| `ghostGUI.exe` | Control panel. Runs the engine, restarts it on save, tray icon |
| `ghostaccel.exe` | The engine. Reads `settings.txt` once at startup |
| `ghostinterception.dll` | Interception user-mode library. Required beside both executables |
| `settings.txt` | Live engine configuration |
| `ghostdriver-setup.exe` | Interception kernel driver installer |

`ghostGUI.exe -m` starts minimised to tray — suitable for a startup shortcut.

## Building from source

```
git clone https://github.com/senn4itsky/GhostAccel.git
```

**Engine** — open `engine\GhostAccel.sln` in Visual Studio 2022, select `Release | x64` or `Release | x86`, build. Requires the MSVC v145 toolset. Import libraries resolve through `$(SolutionDir)libs\`, so the project folder must stay intact. Output lands in `engine\x64\Release\GhostAccel.exe` or `engine\Release\GhostAccel.exe`; rename to `ghostaccel.exe`.

**GUI** — compile `gui\ghostGUI.au3` with [AutoIt3](https://www.autoitscript.com/site/autoit/) 3.3.18 using Aut2Exe. Compile with AutoIt's x64 interpreter for the 64-bit build and x86 for the 32-bit build, or the result won't match the DLL architecture.

Notes on both are in [`docs/BUILDING.md`](docs/BUILDING.md).

## Credits

GhostAccel is a rebrand of InterAccel, which exists because of:

- **povohat** — original concept and acceleration implementation
- **KovaaK** — InterAccel maintenance and the GUI lineage
- **Sidiouth**, **_m00se_** — driver packaging and tooling
- **Francisco Lopes da Silva** — the [Interception](http://www.oblita.com/interception.html) driver

Rebranding, code audit, and maintenance by **dj**.

## Licence

GNU General Public License v3.0 — see [LICENSE](LICENSE).

Includes `GraphGDIPlus.au3` (GPL v3) and works derived from InterAccel, also GPL v3. The Interception driver is redistributed under its own terms; source at [github.com/oblitum/Interception](https://github.com/oblitum/Interception).

Builds are distributed unsigned. That is why Windows shows a SmartScreen warning on first run — unblock the zip before extracting and it stays quiet.
