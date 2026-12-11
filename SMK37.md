# XA347 sull'M-Vave SMK-37 Pro

XA347 è XA (il firmware ispirato al Roland JD-XA, by Luxman) per la tastiera M-Vave SMK-37 Pro, che va bene anche
per la Starrykey 37 Play. Il codice viene da FM1_XA; lo strato hardware dell'SMK-37 è quello di genkigenki
(Felucca, branch `smk37`, kit `fm1-to-smk37`), adattato a mano.

**Stato: mai provato su una tastiera vera.** Prima di installarlo fai il backup completo della flash (kit
fm1-to-smk37, docs/02, sezione 3) e tieni a portata di mano il firmware originale M-Vave.

## Comandi

| Controllo SMK-37 | In XA347 |
|---|---|
| 27 tasti centrali (F3..G5) | i tasti della FM-1, con la dinamica della tastiera (curve di fabbrica) |
| 10 tasti esterni (C3..E3, G#5..C6) | estendono l'estensione: 37 note |
| Pad 1..16 | selezionano la traccia 1..16 (riga in alto 1..8). Colore: arancio patch analogica, blu digitale, giallo batteria; acceso quando la traccia suona, tenue quando tace, bianco la traccia selezionata |
| ARP | arpeggiatore acceso / spento; tenuto premuto: latch (le note continuano quando stacchi le mani) |
| `>` | tenuto premuto: K5..K8 regolano l'arpeggiatore (modalità su / giù / su-giù / casuale, ottave 1..3, velocità da 1/4 a 1/32 con le terzine, gate); toccato: la pagina dell'arpeggiatore resta |
| `<` | quello che sulla FM-1 fa ARP: annulla / rifai, tenuto 1 s cancella la traccia; in registrazione a passi una pausa; nella pagina SONGS, tenuto due volte, cancella la canzone |
| Fader 1..4 | inviluppo della traccia selezionata: Attack, Decay, Sustain, Release (CC73, 75, 80, 72). Il fader prende il controllo solo quando lo muovi |
| FADER BANK | i fader passano all'inviluppo del filtro (CC102..105, parte analogica) e ritorno |
| K1 | MASTER (volume) |
| K2 / K3 / K4 | SELECT / ALGORITHM / PRESETS della FM-1 |
| K5..K8 | suono della traccia: risonanza, cutoff, velocità LFO, drive (64 = la patch com'è) |
| KNOB BANK | K5..K8 passano alle KNOB 1..4 della pagina e ritorno |
| Pitch wheel / mod wheel | pitch bend (±2 semitoni) e CC1 sulla traccia selezionata |
| FX, SCALE, CHORD, NOTE REPEAT, PARA, GLOBE, PATCH, BT | FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE della FM-1 |
| SEQ, SEQ PLAY, SEQ REC, OCTAVE- / + | come sulla FM-1 |
| OCTAVE- + OCTAVE+ all'accensione | calibrazione dei comandi (HARDWARE CALIBRATION) |
| OCTAVE- + OCTAVE+ tenuti 5 s | modalità update |

Il MIDI entra solo dall'USB: l'SMK-37 non ha MIDI IN su TRS (quel pin è una riga della matrice dei tasti).

## Compilare

Lo fa GitHub Actions (`.github/workflows/build.yml`): ad ogni push compila `xa347.fwsc` (Pro e Starrykey),
`xa347-elite.fwsc` e `xa347-mke.fwsc` e li pubblica tra gli artifact. In locale: `sh build.sh` (oppure
`MODEL=elite sh build.sh`) con il toolchain JieLi e l'SDK AC79, vedi BUILDING.md.

## Installare

Dopo il backup, con `python3 tools/fm1_install.py xa347.fwsc` o con la pagina `web/index.html`. Gli installer
scrivono un pacchetto solo sul modello giusto (anche quando finiscono un'installazione rimasta in modalità
update): mai un pacchetto FM-1 su un'SMK-37, né il contrario.

Il primo avvio cancella una volta i dati del firmware originale nell'area di XA (la calibrazione dei tasti,
l'abbinamento Bluetooth e le risorse originali non vengono mai toccati).

## Tornare al firmware originale

Con M-UPGRADE di M-Vave e il pacchetto originale della tua tastiera. XA347 lo accetta solo se la sua area di
avvio è identica a quella già presente sulla tastiera.

## L'arpeggiatore

Suona le note che tieni premute (anche i tasti esterni) sulla traccia selezionata, una dopo l'altra, a tempo con
il brano: quando il brano suona segue i suoi tick, da fermo segue il tempo impostato. In registrazione le note
arpeggiate entrano nel sequencer come quelle suonate a mano. Il tasto ARP è acceso quando l'arpeggiatore è attivo,
`>` quando le manopole K5..K8 sono sull'arpeggiatore.
