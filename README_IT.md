# MisteryEngine (v 1.1.003)

Motore grafico per avventure investigative e punta-e-clicca 2.5D realizzato in **C++17** e **Qt 6**, dotato di editor visivo integrato e compilazione autonoma per singole storie.

## Funzionalità principali

- **Editor Visivo Completo (`F12`)**: consente di costruire stanze, dialoghi, oggetti, aree calpestabili e collegamenti tra locazioni senza modificare manualmente i file `.toml`.
- **Mappa delle Locazioni (`World Map Editor`)**: disposizione visuale su griglia delle stanze (`worldmap.toml`), creazione rapida con doppio clic e generazione automatica dei varchi direzionali (Nord, Sud, Est, Ovest).
- **Sidebar Contestuale**: aggiunta rapida di hotspot, zone invisibili, riquadri testo HTML, duplicazione elementi, gestione livelli Z e feedback visivo di salvataggio.
- **Multi-Walkbox e Percorsi Curvi**: combinazione automatica di più poligoni calpestabili, curvatura regolabile (`0–3`), calcolo percorso attorno agli angoli e punto di partenza trascinabile.
- **Protagonista 2.5D e Controlli Ibridi**: configurazione grafica dello sprite sheet, ordinamento di profondità (`Y-sorting` con `flat` e `baseY`), movimento con mouse e tastiera configurabile (`Frecce` / `WASD`) e controllo prossimità per raccogliere oggetti o scoprire indizi.
- **Dialoghi Ramificati e Inventario**: editor dialoghi ad albero con flag condizionali, catalogo oggetti e combinazioni.
- **Compilazione Condizionale**: eseguibile separato per l'Editor e build Standalone pulita che impacchetta una singola storia e i suoi asset.

## Requisiti e Compilazione

- **Requisiti**: Qt 6 (`core`, `gui`, `widgets`, `multimedia`), compilatore C++17, `toml++` (incluso).
- **Build Editor**: aprire `MisteryEngine.pro` in Qt Creator oppure eseguire `qmake MisteryEngine.pro && make -j$(nproc)`.
- **Build Standalone**: esportare il `.qrc` dal menu *Partita -> Esporta Eseguibile Standalone...* e compilare con `qmake MisteryEngine.pro STANDALONE_STORY=<id_storia> RELEASE_BUILD=1 && make -j$(nproc)`.
- **Pacchetto AppImage (Linux)**: usare `./build_release.sh` (Editor) oppure `./build_release.sh <id_storia>` (Standalone).

## Documentazione

- [Manuale Utente (Italiano)](manual.md)
- [User Manual (English)](manual_en.md)

## Licenza

Distribuito sotto licenza GPL-3.0.
