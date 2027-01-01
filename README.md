# MisteryEngine

Motore per avventure grafiche punta-e-clicca 2.5D scritto in **C++17** e **Qt 6**, con editor visivo integrato e supporto alla compilazione standalone di singole storie.

## Caratteristiche principali
- **Architettura data-driven (TOML)**: stanze, hotspot, oggetti, combinazioni e dialoghi ramificati definiti in file `.toml` leggibili e modificabili.
- **Editor Visivo Integrato (`F12`)**:
  - Posizionamento drag-and-drop di hotspot, zone invisibili sopra sfondi e riquadri testo HTML.
  - Editor inline per dialoghi ramificati con simulatore integrato (`CharactersEditorDialog`).
  - Gestione oggetti e combinazioni (`ItemsCatalogDialog`).
  - Selettore libero della cartella storie e adattamento automatico al tema chiaro/scuro del sistema.
- **Movimento 2.5D**: camminata vincolata a poligoni navigabili (`WalkboxHelper`) con ordinamento di profondità (Y-sorting).
- **Compilazione Condizionale (Editor vs Standalone)**:
  - Build **Editor** completa per creare e modificare storie su disco.
  - Build **Standalone** che esclude l'editor e impacchetta una singola storia (`.toml` + asset) dentro un eseguibile autonomo.

## Requisiti
- **Qt 6** (`core`, `gui`, `widgets`, `multimedia`)
- Compilatore **C++17** (GCC / Clang / MSVC / MinGW)
- `toml++` (header-only incluso nel progetto)

## Compilazione

### 1. Modalità Editor (Sviluppo)
Apri `MisteryEngine.pro` in **Qt Creator** e compila normalmente, oppure da terminale:
```bash
qmake MisteryEngine.pro CONFIG+=release
make -j\$(nproc)
```
L'eseguibile viene generato in `releases/Editor_YYYY-MM-DD/MisteryEngine_Editor`.

### 2. Modalità Standalone (Gioco singolo)
1. Dall'editor, seleziona **Partita → Esporta Eseguibile Standalone...** per generare `standalone_<id_storia>.qrc`.
2. Compila passando `STANDALONE_STORY=<id_storia>`:
```bash
qmake MisteryEngine.pro CONFIG+=release STANDALONE_STORY=caso_sanremo
make -j\$(nproc)
```
L'eseguibile autonomo viene generato in `releases/Standalone_<id_storia>_YYYY-MM-DD/<id_storia>`.

### 3. Creazione AppImage su Linux
È incluso lo script `./build_release.sh` (richiede `linuxdeployqt`):
```bash
./build_release.sh               # Genera l'AppImage dell'Editor
./build_release.sh caso_sanremo  # Genera l'AppImage standalone della storia
```
