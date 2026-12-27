# EasyRPG libretro core with Yume 2kki location names

A fork of [EasyRPG Player](https://github.com/EasyRPG/Player) that shows the
name of the area you're in, the way [YNOproject](https://ynoproject.net) does,
for people who play Yume 2kki offline in RetroArch.

- The name pops up when you enter a new area and fades after a few seconds.
- Press **R3** (right stick click) to show it again, or to hide it.
  You can remap it in EasyRPG's settings menu (Start → Input → *SHOW_LOCATION*).
- Maps that contain several worlds use coordinate boxes, so you get the exact
  sub-area name.

## Install

1. **Core:** Actions → *Build Android libretro core* → Run workflow. Download
   the `easyrpg_libretro_android-arm64` artifact, unzip it, then in RetroArch:
   Main Menu → Load Core → Install or Restore a Core → pick the `.so`.
2. **Names:** Actions → *Generate 2kki locations file* → Run workflow.
   Download the `locations` artifact, unzip it, and put `locations.txt` in
   your Yume 2kki game folder (next to `RPG_RT.ldb`).

Re-run step 2 after 2kki updates to pick up new areas. Without
`locations.txt` the core behaves exactly like normal EasyRPG.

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
