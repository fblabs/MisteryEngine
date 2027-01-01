📖 Manuale di MisteryEngine (v1.0)
MisteryEngine
è un motore per avventure grafiche e investigative data-driven basato su Qt 6 (C++17) e TOML. Tutte le meccaniche di gioco, i dialoghi, le mappe e gli enigmi si scrivono nei file .toml, lasciando il codice C++ pulito e riutilizzabile per infinite storie.
1. Architettura delle Cartelle
Per ogni nuova avventura, crea una sottocartella dentro stories/ e un file risorse .qrc dedicato:

    Regola d'Oro: Ogni file .toml o .png aggiunto su disco deve essere registrato nel .qrc della storia sotto il prefisso /. Dopo ogni modifica, salva (Ctrl + Shift + S), esegui Build -> Rebuild e avvia (Ctrl + R).

2. Configurazione Generale (manifest.toml)
Definisce l'identità dell'avventura e la schermata di partenza.
toml

id = "mia_storia"
title = "Il Segreto della Valle"
author = "Tuo Nome"
startRoom = "paese1/piazza"   # Può essere una stanza o "mappa"

Usa il codice con cautela.

    Per avviare questa storia, imposta startStory("mia_storia"); nel costruttore di MainWindow (mainwindow.cpp).
    I salvataggi vengono isolati automaticamente in ~/.local/share/MisteryEngine/mia_storia/savegame.json.

3. Catalogo Oggetti (items.toml)
Tutti gli oggetti che il giocatore può raccogliere e conservare nell'inventario devono essere dichiarati qui.
toml

[chiave_nucleare]
name = "Chiave Centrale Nucleare"
description = "Una strana chiave a forma di reattore. Apre una porta blindata."
color = "#98c379"                  # Colore di fallback se manca l'icona
icon = "assets/chiave_icon.png"    # Opzionale (ideale: 40x40 px PNG trasparente)

Usa il codice con cautela.
4. Stanze, Mappe ed Enigmi (rooms/*.toml)
Ogni file nella cartella rooms/ rappresenta una schermata in Full HD (1920 x 1080).
Intestazione della Stanza
toml

id = "paese1/piazza"
title = "Valleverde - Piazza"
background = "assets/piazza_bg.png"   # Immagine 1920x1080 px
backgroundColor = "#2c313c"           # Usato se manca l'immagine

Usa il codice con cautela.
Gli Hotspot ([[hotspots]])
Ogni elemento interattivo nella stanza è un blocco [[hotspots]]. A seconda delle proprietà inserite, assume uno di questi 4 ruoli:
A. Oggetto Raccoglibile
L'ID deve coincidere con una voce in items.toml. Una volta raccolto, sparisce dalla stanza e resta nell'inventario.
toml

[[hotspots]]
id = "chiave_nucleare"
name = "Chiave sul tavolino"
sprite = "assets/chiave_scena.png"
x = 450
y = 780
width = 80
height = 80
collectible = true
dialogue = "Hai raccolto una chiave a forma di centrale nucleare!"

Usa il codice con cautela.
B. Esaminare un Dettaglio (Senza requisiti)
Mostra una descrizione nella barra in basso quando ci clicchi sopra.
toml

[[hotspots]]
id = "targa_muro"
name = "Targa in bronzo"
x = 900
y = 300
width = 150
height = 100
color = "#d19a66"
dialogueUnlocked = "C'è inciso: 'Fondato nel 1924'."

Usa il codice con cautela.
C. Porta / Enigma con Oggetto Singolo (requiredItem)
Richiede che il giocatore selezioni un oggetto specifico nell'inventario prima di cliccare. Una volta sbloccato, attiva automaticamente il flag "<id>_unlocked" in memoria.
toml

[[hotspots]]
id = "porta_blindata"
name = "Porta Blindata"
x = 1400
y = 350
width = 220
height = 500
color = "#e06c75"
requiredItem = "chiave_nucleare"
targetRoom = "laboratorio"        # Opzionale: cambia stanza se sbloccato
dialogueLocked = "È chiusa. La serratura ha la sagoma di un reattore."
dialogueUnlocked = "La chiave entra alla perfezione! Entri nel laboratorio."

Usa il codice con cautela.
D. Enigma Multi-Oggetto (requiredItems)
Richiede che il giocatore possieda tutti gli oggetti elencati nell'inventario.
toml

[[hotspots]]
id = "portellone_reattore"
name = "Portellone Principale"
x = 1100
y = 300
width = 250
height = 550
requiredItems = ["chiave_nucleare", "tesserino_magnetico"]
targetRoom = "sala_controllo"
dialogueLocked = "Servono sia la chiave nucleare sia il tesserino magnetico."
dialogueUnlocked = "Doppio consenso accettato: il portellone si apre!"

Usa il codice con cautela.
E. Personaggio nella Stanza
Collega un hotspot a un personaggio definito in characters.toml.
toml

[[hotspots]]
id = "npc_arthur"
type = "character"
characterId = "maggiordomo"
name = "Parla con Arthur"
sprite = "assets/arthur.png"
x = 850
y = 420
width = 260
height = 550

Usa il codice con cautela.
5. Mappa del Mondo e Sottocartelle
Per gestire più paesi o regioni:

    Crea rooms/mappa.toml con l'immagine geografica e un hotspot per ogni paese che punta alla sua piazza principale (es. targetRoom = "paese1/piazza").
    Nelle locazioni esterne di ogni paese, inserisci un hotspot icona che riporta alla mappa (targetRoom = "mappa").
    Puoi bloccare l'accesso a interi paesi sulla mappa aggiungendo requiredItem = "biglietto_treno" all'hotspot del paese.

6. Personaggi e Dialoghi a Bivi (characters.toml)
I dialoghi sono strutturati in nodi. Il dialogo inizia sempre dal nodo start e termina quando una scelta porta a next = "end".
toml

[maggiordomo]
name = "Arthur (Maggiordomo)"
color = "#98c379"

# Nodo iniziale obbligatorio
[maggiordomo.nodes.start]
text = "Buonasera Ispettore. Posso esserle utile?"

[[maggiordomo.nodes.start.choices]]
label = "Dov'era stanotte?"
next = "alibi"

# Domanda condizionale: appare SOLO se il flag è attivo in GameState
[[maggiordomo.nodes.start.choices]]
label = "Ho aperto la porta blindata..."
requiredFlag = "porta_blindata_unlocked"
next = "segreto"

[[maggiordomo.nodes.start.choices]]
label = "Arrivederci."
next = "end"

# Nodo secondario che sblocca un nuovo indizio (setFlag)
[maggiordomo.nodes.alibi]
text = "Ero in cucina. Ma ho visto la Contessa dirigersi verso il porto."
setFlag = "indizio_contessa_porto"

[[maggiordomo.nodes.alibi.choices]]
label = "Un'altra domanda..."
next = "start"

[[maggiordomo.nodes.alibi.choices]]
label = "Grazie, basta così."
next = "end"

Usa il codice con cautela.
7. Guida Rapida alla Grafica (16:9 Full HD)

    Sfondi stanze/mappe: 1920 x 1080 px (.png o .jpg).
    Personaggi: 250–350 px (larghezza) x 500–650 px (altezza), .png con sfondo trasparente.
    Oggetti nella scena: 80–160 px, .png con sfondo trasparente.
    Icone inventario: 40 x 40 px, .png con sfondo trasparente.
    Comandi rapidi in gioco: Ctrl + S (Salva partita), Ctrl + L (Carica partita).

Copia pure questo testo in un file MANUALE_MISTERY_ENGINE.md dentro la cartella del progetto! Se vuoi, possiamo generare direttamente un file .md scaricabile oppure aggiungere un ultimo capitolo al manuale quando espanderai il motore in futuro.
Le risposte dell'AI potrebbero contenere errori. Scopri di più
Vai al prompt precedente
La risposta di AI Mode è pronta
Chiedi informazioni su
