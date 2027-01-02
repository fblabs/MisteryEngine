# Manuale Utente — MisteryEngine (v 1.1.002)

**MisteryEngine** è un motore grafico per avventure investigative e punta-e-clicca 2.5D basato su **C++17** e **Qt 6**, dotato di editor visivo integrato (`F12`) e compilazione autonoma per singole storie.

---

## 1. Avvio e Comandi Principali

* **SplashScreen & Avvio**: all'avvio viene mostrato lo splash screen con il numero di build corrente (`v 1.1.002`). L'Editor si apre massimizzato; le build Standalone si avviano a schermo intero.
* **`F11`**: attiva o disattiva la modalità schermo intero (Fullscreen) in qualsiasi momento.
* **`F12`**: attiva o disattiva la **Modalità Editor** (disponibile nella build Editor).
* **`Ctrl + S` / `Ctrl + L`**: salva o carica rapidamente la partita corrente.
* **Movimento Protagonista (Gioco)**:
  * **Mouse**: clic sinistro su un punto del pavimento per camminare (con aggiramento automatico degli angoli e rispetto delle walkbox). Clic su un hotspot per avvicinarsi automaticamente se fuori portata e interagire.
  * **Tastiera**: movimento continuo tramite **Frecce direzionali** o **WASD**; tasto **`E`** o **`Spazio`** per interagire con l'oggetto puntato o più vicino. I tasti sono personalizzabili dal menu *Partita -> Comandi Tastiera...*.

---

## 2. Struttura di una Storia

Ogni storia risiede in una propria sottocartella dentro `stories/<id_storia>/`:

* `manifest.toml`: titolo, autore e stanza iniziale (`startRoom`).
* `items.toml`: catalogo globale degli oggetti raccoglibili e regole di combinazione.
* `characters.toml`: personaggi e alberi di dialogo ramificati.
* `rooms/<id_stanza>.toml`: definizione di ciascuna locazione (sfondo, protagonista, walkbox, hotspot e riquadri testo).
* `assets/`: immagini di sfondo, sprite sheet, icone e file multimediali.
* `worldmap.toml`: disposizione visuale delle locazioni nell'Editor (generato automaticamente, escluso dalle build Standalone).

---

## 3. Editor Visivo Integrato (`F12`)

Premendo **`F12`** compare la barra laterale destra (**Editor Scena**) che consente di costruire l'intera avventura senza modificare manualmente i file `.toml`:

### A. Mappa delle Locazioni (`Mappa...`)
* **Topografia visuale**: trascina le schede delle stanze sulla griglia per organizzarle spazialmente (Nord, Sud, Est, Ovest).
* **Creazione rapida**: fai **doppio clic su una cella vuota** della griglia per creare subito una nuova locazione già posizionata.
* **Collegamento direzionale automatico**: clicca **Collega 2 Locazioni (Porta/Varco)...** per generare automaticamente nei file `.toml` delle due stanze gli hotspot di passaggio già posizionati sul bordo corrispondente dello schermo (Est = destra, Ovest = sinistra, Nord = alto, Sud = basso), con opzione per il varco di ritorno.
* **Apertura rapida**: fai **doppio clic su un nodo** nella mappa per aprire subito quella locazione nell'Editor.

### B. Sfondo e Protagonista (`Sfondo / PG...`)
* Permette di impostare titolo, immagine di sfondo o colore base della stanza.
* **Abilita Protagonista**: attiva il personaggio camminabile nella stanza, importa la sua sprite sheet (copiata automaticamente in `assets/sprites/`), imposta numero di frame, velocità animazione (`ms`) e velocità di camminata (`px/s`).

### C. Multi-Walkbox e Percorsi Curvi
* **`+ Walkbox`**: aggiunge un poligono calpestabile con maniglie draggabili agli angoli e un **pallino verde** per il punto di partenza (`PlayerStart`).
* **Combinazione aree**: sovrapponendo più walkbox nella stessa stanza, il motore le fonde automaticamente in un'unica area continua (ideale per stanze a L, corridoi o aggiramento di tavoli e colonne).
* **Curvatura (`Curva: 0-3`)**: arrotonda gli spigoli dei poligoni per creare sentieri e stanze curve.
* **Comandi sui vertici**: **doppio clic** vicino a un bordo per aggiungere un vertice; **tasto destro** su una maniglia (oppure uso della palette a tendina nella sidebar) per eliminare un vertice o un'intera walkbox.

### D. Hotspot, Zone Invisibili e Testi HTML
* **`+ Hotspot / Item`**: crea un oggetto raccoglibile, un punto interattivo/porta o un personaggio.
* **`+ Zona Invisibile`**: crea rapidamente un'area interattiva trasparente da posizionare sopra dettagli disegnati nello sfondo.
* **`+ Riquadro Testo / Link (T)`**: inserisce testi o documenti con supporto HTML e collegamenti interni (`<a href='text:pagina2'>` o `<a href='room:altra_stanza'>`).
* **Proprietà / Azioni...**: permette di configurare flag richiesti/sbloccati, oggetti necessari, consumo oggetti, raggio di prossimità (`interactRange`), ordine di profondità 2.5D (`flat` e `baseY`) ed animazioni sprite sheet.
* **Salva Stanza su Disco (.toml)**: salva tutte le modifiche della locazione corrente con conferma visiva immediata.

---

## 4. Database Globali e Esportazione Standalone

* **Oggetti (`items`)**: editor grafico per definire nome, descrizione, icona e combinazioni tra due oggetti dell'inventario (`oggettoA+oggettoB`).
* **Dialoghi (`chars`)**: editor ad albero per nodi di dialogo, scelte condizionate da flag e simulatore di conversazione integrato.
* **Esporta Eseguibile Standalone**: dal menu *Partita -> Esporta Eseguibile Standalone...* si genera il file `.qrc` della storia; compilando con `qmake MisteryEngine.pro STANDALONE_STORY=<id_storia> RELEASE_BUILD=1` si ottiene un eseguibile autonomo privo dell'editor.
