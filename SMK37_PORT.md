# Port di XA sull'SMK-37: dove eravamo

Note per riprendere il lavoro in una nuova sessione (by Luxman, con Claude).

## Lo stato del repository

- Le cartelle del repository possono essere indietro: l'ultima versione dei sorgenti è in **xa_update.zip**, nella cartella
  principale. `build.sh` lo scompatta sopra il progetto prima di compilare (vedi `build.sh`). Come primo passo con
  l'accesso in scrittura: scompattare `xa_update.zip` sopra l'albero, fare il commit dei file al loro posto, poi
  togliere `xa_update.zip` e la parte di `build.sh` che lo usa.
- Nella cartella principale, in `firmware/` e in `firmware/src/dsp/` ci sono copie di file caricate per errore
  (app.js, build.py, gm.c, main.c, ui.c, ... fuori posto): vanno cancellate. Le versioni giuste sono quelle dentro
  `firmware/src/...`, `tools/`, `tests/`, `web/`.
- Tutti i test host passano (`sh tests/run_tests.sh`). La build FM-1 (GitHub Actions) produce `fm1xa.fwsc`,
  identità `FM-1_760`, ed è stata installata e funziona sulla FM-1 di prova (schermata XA by Luxman).

## Cosa c'è in XA

- 128 preset: 1-64 sezione digitale polifonica (motore a voci di FM1-LA con 28 onde additive, supersaw, filtro sulle
  onde), 65-128 sezione analogica monofonica (`firmware/src/dsp/xa_analog.h`, `xa_patches.h`). 8 voci di partenza.
- Controller MIDI di suono (CC 5, 16-19, 71-77, 79, 80) su tutte le patch: tabella nel README.

## Il port dell'SMK-37 Pro

- Le scelte del proprietario sono in `smk37-port.yaml` (formato del kit genkigenki/fm1-to-smk37): solo il modello
  Pro, pad = selezione delle 16 tracce (arancio analogico, blu digitale, giallo batteria), 10 tasti in più che
  estendono la tastiera, fader = A D S R (CC73, 75, 80, 72) sulla traccia selezionata, K1-K4 come sull'FM-1
  (MASTER, SELECT, ALGORITHM, PRESETS), K5-K8 = risonanza, cutoff, velocità LFO, drive; KNOB BANK alterna K5-K8 con
  KNOB 1-4 dell'FM-1; FADER BANK: fader sull'inviluppo del filtro; < > traccia precedente / successiva.
- Modello per il board layer: genkigenki/Felucca, branch `smk37` (commit b67312c su Felucca 1.6.1). La HAL di
  FM1-XA coincide con Felucca 1.6 tranne `fm1_input.h` e `fm1_usb.h`; main, storage, usb, ota, ui sono di FM1-GM
  e vanno adattati a mano. Seguire AGENTS.md del kit (aree protette della flash, build FM-1 byte-identica, il
  proprietario fa ogni installazione dopo un backup completo).
- Da sapere: sull'SMK-37 il MIDI entra solo dall'USB (niente TRS in); il primo avvio cancella le impostazioni del
  firmware originale (la calibrazione resta; si torna all'originale con M-UPGRADE di M-Vave).

## XA347 (11 dicembre 2026, sera)

Il proprietario ha scelto un firmware dedicato solo all'SMK-37 Pro, in un repository nuovo (SMK37_XA), di nome
**XA347**. Fatto: tutto lo strato di sistema (mappa flash con allow-list e guardie, store e canzoni, update,
loader, identità `SMK-37 Pro_760`, pacchetti xa347*.fwsc, installer con controllo del modello), lo strato
della scheda (input, LCD, LED dei pulsanti, pad RGB) e la mappatura di smk37-port.yaml (SMK37.md), più i CC
102..105 per l'inviluppo del filtro e l'animazione d'avvio granulare. Test host tutti verdi; mai compilato con
il toolchain JieLi né provato su una tastiera: la prima build è di GitHub Actions, poi il giro sul dispositivo
(AGENTS.md del kit, passo 6) dopo il backup.
