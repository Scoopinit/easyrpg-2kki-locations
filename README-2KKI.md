# EasyRPG libretro core with Yume 2kki location names

A fork of [EasyRPG Player](https://github.com/EasyRPG/Player) that shows the
name of the area you're in, the way [YNOproject](https://ynoproject.net) does,
for people who play Yume 2kki offline in RetroArch.

> **Only works on 64-bit Android** (RetroArch with the EasyRPG core).

## Install

Download both files from the [Releases](../../releases) page and save them
somewhere easy to reach, such as RetroArch's default `RetroArch/downloads`
folder.

**Part 1: the modded EasyRPG core**

In RetroArch: **Main Menu → Load Core → Install or Restore a Core** → select
`easyrpg_libretro_android.so`. This replaces your EasyRPG core.

*To go back to the default core:* **Online Updater → Core Downloader →
RPG Maker 2000/2003 (EasyRPG)**. It replaces the modded core.

**Part 2: the location names file**

Put `locations.txt` in your Yume 2kki game folder (usually named ゆめ2っき,
next to `RPG_RT.ldb`). Without this file the core behaves exactly like normal
EasyRPG.

## How to use

- If everything is installed correctly, names pop up automatically when you
  enter a new area and fade after a few seconds.
- Press **R3** to show the name again, or to hide it. You can remap it in
  EasyRPG's settings (**Start → Input → SHOW_LOCATION**).
- Maps that contain several worlds use coordinate boxes, so you get the exact
  sub-area name, and some names depend on where you came from, the same way
  YNO handles them.

## Which 2kki version?

Each release says which Yume 2kki version its `locations.txt` was made for,
and the first lines of the file show the date it was generated. Areas added
in newer 2kki versions show no name until the file is regenerated (and the
Yume Wiki Map IDs pages list them).

## Known issues

- Android 64-bit only for now.
- Some areas may show no name or the wrong name. Please report them in
  [Issues](../../issues) with the area name, the map ID if you know it, and
  the route you took.

## Transparency and safety

This project was made with AI assistance (Anthropic's Claude) and tested by
hand on Android. To make it easy to check what it does:

- **Small, readable changes.** Compared to EasyRPG Player, this fork adds
  `src/location_overlay.cpp` / `.h` (the name overlay), a new
  `SHOW_LOCATION` button, a few lines to hook them in, the generator script
  in `tools/2kki/`, and the build workflows. Everything else is upstream
  EasyRPG code. You can see every change in the
  [commit history](../../commits/master).
- **Built in public.** Release files are built by GitHub Actions directly from
  this repository's source, and the build logs are public.
- **No network access, no file writing.** The added code only reads
  `locations.txt` from the game folder and draws text on screen.

- **Pinned inputs.** The build only accepts the exact EasyRPG library
  download it was checked with (by SHA-256 fingerprint), and stops if it
  ever changes.
- **Name length limits.** The overlay ignores overly long lines and shortens
  overly long names, so an unusual `locations.txt` can't cause problems.

### Checking your download

Each release lists the SHA-256 checksum of its files, and every file is
signed by GitHub as built by this repository's public workflow.

- **Checksum:** compare the release's checksum with your file's (on Windows:
  `certutil -hashfile easyrpg_libretro_android.so SHA256`).
- **Build attestation:** with the [GitHub CLI](https://cli.github.com/), run
  `gh attestation verify easyrpg_libretro_android.so --repo Scoopinit/easyrpg-2kki-locations`,
  or see the repository's Attestations page.

### Reviews welcome

The changes are small and the code is open. If you know C++ and want to look
it over, feedback is very welcome in [Issues](../../issues).

If you're not comfortable installing a modified core, the original EasyRPG
core keeps working as normal.

## Building it yourself

Both files are built with GitHub Actions in this repository:

- **Build Android libretro core** builds the core.
- **Generate 2kki locations file** rebuilds `locations.txt` from Yume Wiki
  and ynolocations. Run it after 2kki updates to pick up new areas.

## Credits and licenses

- **Code:** based on [EasyRPG Player](https://github.com/EasyRPG/Player),
  licensed under the GNU GPL v3. This fork, including the location overlay
  and the generator script, is GPLv3 as well.
- **Location names** (`locations.txt`) are generated from:
  - the [Yume Wiki](https://yume.wiki/2kki/Map_IDs) Map IDs pages, licensed
    under [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/)
  - [ynoproject/ynolocations](https://github.com/ynoproject/ynolocations),
    by the YNOproject team

  A generated `locations.txt` is shared under CC BY-NC-SA 4.0: credit
  Yume Wiki and YNOproject, no commercial use, and share changes under the
  same license. The names are not stored in this repository; they are
  fetched each time the generator runs.

Thanks to the Yume Wiki editors and the YNOproject team, whose work made
this possible.
