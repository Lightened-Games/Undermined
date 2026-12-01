# Undermined

*Listen to the water. Find the tunnel. Cave it in.*

A third-person siege defence and deduction game made in **Unreal Engine 5.8** with gameplay written entirely in C++.

![Following a ripple ring across the courtyard](media/shot1.jpg)

## About

Your castle is under siege and sappers are tunnelling beneath it. Set bowls of water around the courtyard: the water trembles when someone digs nearby, and once it settles a gold ring shows how far away the digging is. Three rings cross where they dig. Dig down there to cave the tunnel in. Your own footsteps and the enemy's catapult stones ripple the water too, and every cave-in leaves a sinkhole while the next teams dig deeper and fainter.

**Goal:** Hold until relief arrives at 90 seconds. Keep the keep standing and lose no more than two walls.

![Gameplay](media/gameplay.gif)

**[Watch the full gameplay video (MP4, with sound)](media/gameplay.mp4)**

## Controls

| Key | Action |
|---|---|
| W A S D | Move |
| Mouse | Turn the camera |
| E | Set down or lift a bowl |
| Space | Dig down (4 s) |
| Right mouse (hold) | Survey from above |
| Mouse wheel | Zoom |
| R | Restart |
| Esc | Menu |

## Highlights

- Find tunnels by triangulating ripple rings from bowls of water
- Your own steps and catapult stones add false readings
- Each cave-in leaves a sinkhole; later teams dig deeper and fainter
- A full castle courtyard under siege

## Screenshots

| | |
|---|---|
| ![Start screen](media/shot2.jpg)<br>Start screen | ![Setting a bowl of water down](media/shot3.jpg)<br>Setting a bowl of water down |
| ![Reading the rings](media/shot4.jpg)<br>Reading the rings | ![Caved in](media/shot5.jpg)<br>Caved in |
| ![Relief has come](media/shot6.jpg)<br>Relief has come |  |

## Play it

1. Install **Unreal Engine 5.8** (Epic Games Launcher) and **Visual Studio 2022** with the *Game development with C++* workload.
2. Download `Undermined-UE5.8-project.zip` from the [Releases](../../releases) page and unzip it.
3. Double-click `Undermined.uproject` and say **Yes** when it asks to build the modules.
4. Press **Play** in the editor, or right-click the `.uproject` and choose *Launch game*.

This repository holds the source and config. The levels, art and audio (`Content/`) are only in the release zip, because they are too large for git.

## Project layout

| Folder | What's in it |
|---|---|
| `Source/Undermined/` | all gameplay code (C++) |
| `Config/` | engine, input and game settings, including tuning values |
| `media/` | screenshots for this page |

## Credits and licence

Third-party assets (all free to use and redistribute) are listed with their authors and licences in [CREDITS.md](CREDITS.md). The licence and notice files that came with them are in [licenses/](licenses/) and in the release zip.
The code and original content are **all rights reserved**: see [LICENSE](LICENSE).
