# MisteryEngine (v 1.1.002)

🌐 *[Leggi in Italiano](README_IT.md)*

A 2.5D point-and-click detective and adventure game engine built with **C++17** and **Qt 6**, featuring a built-in visual scene editor and standalone compilation for individual stories.

## Key Features

- **Full Visual Editor (`F12`)**: build rooms, branching dialogues, items, walkable areas, and location connections without manually editing `.toml` files.
- **World Map Editor**: visual snap-to-grid layout of all locations (`worldmap.toml`), instant room creation via double-click, and automatic generation of directional exits (North, South, East, West).
- **Contextual Sidebar**: quick creation of hotspots, invisible zones, HTML text boxes, item duplication, Z-order sorting, and animated save feedback.
- **Multi-Walkbox & Curved Paths**: automatic merging of overlapping walkable polygons, adjustable corner curvature (`0–3`), inner-corner pathfinding, and draggable starting position (`PlayerStart`).
- **2.5D Protagonist & Hybrid Controls**: visual sprite sheet setup, depth sorting (`Y-sorting` with `flat` and `baseY`), mouse + customizable keyboard movement (`Arrow Keys` / `WASD`), and proximity checks for collecting items or discovering clues.
- **Branching Dialogues & Inventory**: tree-based dialogue editor with flag conditions, item catalog, and two-item combination recipes.
- **Conditional Compilation**: separate executable for the Editor and clean Standalone builds packaging a single story and its assets.

## Requirements & Building

- **Requirements**: Qt 6 (`core`, `gui`, `widgets`, `multimedia`), C++17 compiler, `toml++` (included).
- **Build Editor**: open `MisteryEngine.pro` in Qt Creator or run `qmake MisteryEngine.pro && make -j$(nproc)`.
- **Build Standalone**: export the `.qrc` from *Game -> Export Standalone Executable...* and compile with `qmake MisteryEngine.pro STANDALONE_STORY=<story_id> RELEASE_BUILD=1 && make -j$(nproc)`.
- **AppImage Packaging (Linux)**: run `./build_release.sh` (Editor) or `./build_release.sh <story_id>` (Standalone).

## Documentation

- [User Manual (English)](manual_en.md)
- [Manuale Utente (Italiano)](manual.md)

## License

Licensed under the GPL-3.0 License.
