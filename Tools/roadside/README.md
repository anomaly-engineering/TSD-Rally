# What stands beside the road

Side roads that are closed off, farms, filling stations, houses, chapels, sheds, power lines, fences. Everything is placed from the seed of the road.

| Part | Where |
|---|---|
| What stands where, side roads, yards, what is solid | `Source/TSDRally/Rally/Private/Sites.inl` (part of `Stage.cpp`) |
| Drawing it | `Source/TSDRally/RallyRoadside.cpp` |
| Checks for all maps and many seeds | `Tests/roadside/main.cpp`. `roadside <map> <seed> <level>` lists the places of one road |
| Models | `kit.py` (shapes), `build.py` (walls, windows, roofs), `models.py` (the things) |
| Words and signs | `print.ps1` |
| Import | `import.py` |
| Light copies of the cars, for those parked beside the road | `cars.py` |

## Making it again

1. `print.ps1` draws `Import/Roadside/T_Print.png`.
2. `models.py` with a Python that has Blender's `bpy` writes `Import/Roadside/Roadside.glb`.
3. `UnrealEditor-Cmd.exe TSDRally.uproject -run=pythonscript -script=<full path of import.py> -AllowCommandletRendering` fills `Content/Rally/Roadside`.
4. The same with `cars.py` and `-EnablePlugins=GeometryScripting` after the cars have changed.
5. `clean.py` takes the name of the Windows user out of the imported textures.

A thing in `Sites.inl` is drawn with the model of the same name, or with `Name0`, `Name1`... by its `Look`. Models named `...Snow` lie on top where there is snow. When the size of a model changes, change its solid boxes in `Sites.inl` too.

## Looking at it

`-RallyBare` leaves it all out. `-RallyPlaceLook=Back,Up,Out` puts the camera before the place nearest to the car; use it with `-RallyShots=<distances>` and `-RallyTest=<port>`. `-RallyPlaceCost` with it logs the frame time with and without.

## Sources

The models, signs and all names on them were made for this game. The surfaces are photographs from [Poly Haven](https://polyhaven.com), licence CC0 (free for any use):

| Set | By |
|---|---|
| painted_plaster_wall, clay_roof_tiles | Amal Kumar |
| old_stone_wall, rusty_corrugated_iron | Charlotte Baglioni |
| stacked_stone_wall, weathered_plank_siding, pine_bark | Dimitrios Savva |
| weathered_planks | Dario Barresi, Dimitrios Savva |
| corrugated_iron | Jenelle van Heerden, Dimitrios Savva |
| concrete_wall_007 | Dario Barresi, Rico Cilliers, Charlotte Baglioni |
| wood_planks_grey, roof_slates_03, rough_wood, rusty_metal_02, reed_roof_03, red_brick_03 | Rob Tuytel |

`textures.ps1` cuts the ridge off `roof_slates_03`; the others are as they came.
