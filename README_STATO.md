# MisteryEngine - Stato Progetto (Checkpoint v1)

## Ambiente
- OS: CachyOS (Arch Linux)
- Framework: Qt 6 (Qt Widgets) + qmake + C++17
- Libreria dati: toml++ (`#include <toml++/toml.hpp>`)
- Risorse: impacchettate in `resources.qrc` sotto prefisso `/`

## Funzionalità Già Implementate
1. **Caricamento Stanze (`rooms/*.toml`)**: sfondi (`background` PNG o `backgroundColor`), hotspot cliccabili (`HotspotItem`) con tooltip, oggetti raccoglibili (`collectible = true`), porte/serrature (`requiredItem`) e cambio stanza (`targetRoom`).
2. **Inventario (`items.toml`)**: barra orizzontale in basso (`QListWidget` in `IconMode`) con nome, icona PNG/colore e descrizione al clic.
3. **Dialoghi a Scelta Multipla (`characters.toml`)**: nodi (`[personaggio.nodes.start]`), pulsanti dinamici (`QPushButton`), attivazione indizi (`setFlag`) e domande condizionali (`requiredFlag`).
4. **Memoria e Salvataggi (`GameState`)**: salvataggio/caricamento su disco in `~/.local/share/MisteryEngine/<storyId>/savegame.json` tramite menu `Partita -> Salva/Carica` (`Ctrl+S` / `Ctrl+L`).
5. **Grafica UI**: tema scuro *Noir* via Qt StyleSheet (`setupTheme()`) e adattamento automatico della scena alla finestra (`fitInView`).

## Prossimi Sviluppi Pianificati
- Meccanica `giveItem`: ottenere un nuovo oggetto risolvendo un enigma (usando un oggetto su un altro).
- Selettore storie (`Partita -> Cambia Storia`) per caricare più avventure da `manifest.toml`.
- Audio (`QtMultimedia`): musica in loop e suoni effetti.
