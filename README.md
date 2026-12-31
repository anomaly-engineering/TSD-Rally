# TSD Rally: Time-Speed-Distance

A rally game made with Unreal Engine 5.9: keep to the target average speed over generated stages.
Five types of car with three bodies each, damage, telemetry over UDP for haptics.

## Folders

- `Source` – the game's code
- `Content` – the finished cars, trees, ground, fonts and menu music
- `Import` – the files the content was imported from
- `Tools` – scripts that build the cars, import everything and package the game
- `Tests` – tests

Large files are stored with Git LFS, so install Git LFS before cloning.

## Build

1. Install Unreal Engine 5.9 and Visual Studio with the C++ tools.
2. Clone the project and open `TSDRally.uproject`; let it build the code.
3. `Tools/package.ps1` makes the standalone game in `Game`. Its paths are for the original PC, so check them first.

The finished game is not included here.

The font Barlow Condensed is under the SIL Open Font License (`Content/Rally/Fonts/OFL.txt`).