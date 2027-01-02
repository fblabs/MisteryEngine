# User Manual — MisteryEngine (v 1.1.002)

**MisteryEngine** is a 2.5D point-and-click detective and adventure game engine built with **C++17** and **Qt 6**, featuring a built-in visual editor (`F12`) and standalone compilation for individual stories.

---

## 1. Startup & Main Controls

* **SplashScreen & Startup**: at launch, a splash screen displays the current build number (`v 1.1.002`). The Editor starts maximized, while Standalone builds start in fullscreen mode.
* **`F11`**: toggles fullscreen mode at any time.
* **`F12`**: toggles **Edit Mode** (available in the Editor build).
* **`Ctrl + S` / `Ctrl + L`**: quick-saves or quick-loads the current game session.
* **Protagonist Movement (Gameplay)**:
  * **Mouse**: left-click anywhere on the walkable floor to move (automatically navigating around inner corners and curved walkboxes). Clicking an out-of-range hotspot makes the character walk up to it before interacting.
  * **Keyboard**: smooth continuous movement via **Arrow Keys** or **WASD**; press **`E`** or **`Space`** to interact with the hovered or nearest hotspot. Key bindings can be customized from *Game -> Keyboard Controls...*.

---

## 2. Story Folder Structure

Each story lives in its own subdirectory under `stories/<story_id>/`:

* `manifest.toml`: title, author, and starting room (`startRoom`).
* `items.toml`: global catalog of collectible items and combination recipes.
* `characters.toml`: characters and branching dialogue trees.
* `rooms/<room_id>.toml`: individual location setup (background, player configuration, walkboxes, hotspots, and text boxes).
* `assets/`: background images, sprite sheets, icons, and media files.
* `worldmap.toml`: visual layout of locations inside the Editor (auto-generated, excluded from Standalone builds).

---

## 3. Built-in Visual Editor (`F12`)

Pressing **`F12`** opens the right-hand **Scene Editor** sidebar, allowing you to build your entire adventure without manually editing `.toml` files:

### A. World Map Editor (`Map...`)
* **Visual Topology**: drag location cards across the snap-to-grid canvas to organize your world spatially (North, South, East, West).
* **Quick Creation**: **double-click any empty grid cell** to immediately create a new location at that spot.
* **Automatic Directional Exits**: click **Connect 2 Locations (Door/Exit)...** to automatically inject exit hotspots into both `.toml` room files, pre-positioned on the matching screen edge (East = right, West = left, North = top, South = bottom), with an option for a two-way return exit.
* **Instant Navigation**: **double-click any location node** on the map to open it directly in the Scene Editor.

### B. Background & Protagonist Setup (`Background / PG...`)
* Configure the room title, background image, or base background color.
* **Enable Walkable Protagonist**: activates the playable character in the room, imports its sprite sheet (automatically copied to `assets/sprites/`), and lets you set frame count, animation speed (`ms`), and walking speed (`px/s`).

### C. Multi-Walkbox & Curved Paths
* **`+ Walkbox`**: adds a walkable polygon with draggable corner handles and a **green handle** for the player starting point (`PlayerStart`).
* **Merging Walkable Areas**: overlapping multiple walkboxes in the same room automatically merges them into a single continuous walkable perimeter (ideal for L-shaped rooms, hallways, or walking around tables and pillars).
* **Curvature (`Curve: 0-3`)**: smooths polygon corners to create curved paths and rounded rooms.
* **Vertex Controls**: **double-click** near an edge to insert a new vertex; **right-click** a handle (or use the sidebar walkbox dropdown) to delete a single vertex or an entire walkbox.

### D. Hotspots, Invisible Zones & HTML Text Boxes
* **`+ Hotspot / Item`**: creates a collectible item, an interactive object/door, or a character.
* **`+ Invisible Zone`**: quickly creates a transparent interactive area to place over details drawn in the background image.
* **`+ Text Box / Link (T)`**: places formatted HTML text or documents supporting internal links (`<a href='text:page2'>` or `<a href='room:other_room'>`).
* **Properties / Actions...**: configure required/unlocked flags, required items, item consumption, interaction range (`interactRange`), 2.5D depth sorting (`flat` and `baseY`), and sprite sheet animations.
* **Save Room to Disk (.toml)**: writes all changes for the current location with immediate visual button feedback.

---

## 4. Global Databases & Standalone Export

* **Items (`items`)**: visual editor for item names, descriptions, icons, and two-item inventory combinations (`itemA+itemB`).
* **Dialogues (`chars`)**: tree-based dialogue editor with flag-gated choices and a built-in conversation simulator.
* **Export Standalone Executable**: from *Game -> Export Standalone Executable...*, generate the story's `.qrc` resource file; compile with `qmake MisteryEngine.pro STANDALONE_STORY=<story_id> RELEASE_BUILD=1` to produce a self-contained game executable without the editor.
