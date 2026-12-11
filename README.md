# FM1-XA

**XA347, per M-Vave SMK-37 Pro:** questo repository è la versione per l'SMK-37 Pro. Vedi [SMK37.md](SMK37.md) per comandi, compilazione, installazione e ritorno al firmware originale.

Firmware alternativo per la **M-VAVE FM-1** ispirato al crossover analogico/digitale **JD-XA**: parti "analogiche" monofoniche accanto a parti digitali polifoniche. By Luxman.

È un fork di FM1-LA (a sua volta fork di [FM1-GM](https://github.com/jartificer/fm1-gm), GPL-3.0).

## I 128 preset

Tutti sull'architettura XA, in due sezioni.

**Sezione digitale, programmi 1..64** (polifonica): il motore a voci ereditato da FM1-LA (due parziali per tono, toni WHOLE / DUAL / SPLIT, inviluppi a cinque stadi, due LFO, ring), ma costruito su:
- 28 onde cicliche create da zero con la sintesi additiva (`tools/gen_la_pcm.py`): archi, ottoni, cori "Ee" e "Oh", piano, piano elettrico, clavinet, clavicembalo, flauto, oboe, basso, campane tubolari, Wire, Mellow, Formant Saw, impulso 12 %, più le 12 onde di LA;
- un oscillatore **supersaw** (sette denti di sega scordati);
- il filtro (TVF) anche sulle onde, come sui synth digitali moderni;
- dei campioni di LA restano solo un click, un respiro e due rumori (circa 30 KB).

| Saws (1-8) | Trance Stack, Supersaw Pad, Hoover Rave, Saw Choir, Wide Unison, Sweep Saws, Dark Swarm, Euphoria |
|---|---|
| Strings (9-16) | XA Strings, Chamber Str, Slow Strings, Pizz Strings, Synth Strings, Tremolo Str, Octave Str, Cello Solo |
| Brass (17-24) | Brass Section, Soft Horns, Brass Stab, Brass Swell, Synth Brass, Fanfare, Low Brass, Brass Pad |
| Keys (25-32) | XA Piano, Bright Piano, Tine EP, Wire EP, Digi Keys, Drawbar Organ, Perc Organ, Mellow Keys |
| Voices (33-40) | Choir Ee, Choir Oh, Vox Pad, Breath Choir, Formant Pad, Spirit Voice, Ooh Pad, Choir Bells |
| Bells (41-48) | Tubular Bells, Glass Bells, Ring Bells, Music Box, Wire Bells, Gamelan, Vibes, Crystal |
| Drones (49-56) | Formant Drone, Mellow Drone, Saw Drone, Dark Matter, Deep Swell, Organ Drone, Choir Drone, Wire Drone |
| Techno (57-64) | Wire Stab, Chord Stab, Digi Sweep, Glitch Pluck, Acid Poly, Detroit Pad, Rave Organ, Noise Hats |

**Sezione analogica, programmi 65..128** (`firmware/src/dsp/xa_analog.h`, `xa_patches.h`): ogni canale MIDI con una di queste patch diventa una parte monofonica: due oscillatori a banda limitata (dente di sega, impulso con PWM, triangolo, sinusoide, rumore), hard sync, ring, cross-mod, sweep del pitch di osc 2, drive, filtro ladder 24/12 dB o passa-alto / passa-banda, due ADSR, LFO, portamento e legato.

| XA Bass (65-72) | Saw Bass, Acid Line, Sub Square, Pluck Bass, PWM Bass, Fifth Growl, Sync Bass, Round Bass |
|---|---|
| XA Lead (73-80) | Twin Saw, Square Lead, Reso Lead, Whistle, Fifth Lead, Thin Pulse, Breath Lead, Fat Lead |
| XA Sync (81-88) | Sync Lead, Sync Sweep, Sync Stab, Ring Bell, Ring Lead, X-Mod Growl, X-Mod Metal, Sync Scream |
| XA Mono (89-96) | Mono Brass, Mono Pluck, Mono Perc, Slow Filter, Noise Tone, Analog Kick, Zap FX, Drone |
| XA Acid (97-104) | Acid Saw, Acid Square, Acid Scream, Acid Wobble, Acid Sub, Acid Nasal, Acid Slide, Acid Metal |
| XA Drone (105-112) | Low Drone, Fifth Drone, Ring Drone, X-Mod Drone, Wind Drone, Sync Drone, Pulse Drone, Abyss |
| XA Rave (113-120) | Techno Stab, Sync Zap, Wobble, Blip, Hi-Hat, Analog Snare, Rave Lead, Pump Bass |
| XA Pluck (121-128) | Saw Pluck, Pulse Pluck, Marimba, Kalimba, Fifth Pluck, Sync Pluck, Wood Pluck, Soft Pluck |

Tutti i nomi e i suoni sono originali. I livelli della sezione digitale sono bilanciati da `tools/la_level.py`, quelli analogici sullo stesso riferimento.

## Controllo da un controller MIDI

Le note e i controller arrivano dall'USB e dalla presa TRS (MIDI tipo A). Con **MIDI IN** su TRACK (impostazioni) qualsiasi canale suona la traccia selezionata e i controller vanno a quella; su MULTI la FM-1 è un modulo a 16 canali, un canale per traccia. Con **MIDI OUT** acceso, quello che arriva e quello che suona il sequencer escono anche dall'USB.

Su qualsiasi patch, digitale o analogica, questi controller muovono il suono del canale. 64 è la patch così com'è; sotto e sopra la spostano nei due versi. CC121 (reset all controllers) la rimette com'era.

| CC | Comando | Digitale | Analogica |
|---|---|---|---|
| 1 | Mod wheel: vibrato | sì | sì |
| 5 | Glide (portamento): 0 spento, 64 quello della patch, 127 lungo | | sì |
| 16 | Drive | | sì |
| 17 | Livello dell'oscillatore 2 | | sì |
| 18 | Cross-mod | | sì |
| 19 | Sweep del pitch dell'oscillatore 2 (il suono del sync) | | sì |
| 71 | Risonanza | sì | sì |
| 72 | Release (da 1/16 a 16 volte) | sì | sì |
| 73 | Attacco (da 1/16 a 16 volte) | sì | sì |
| 74 | Cutoff (5 ottave in giù o in su) | sì | sì |
| 75 | Decay (da 1/16 a 16 volte) | sì | sì |
| 76 | Velocità del vibrato / LFO | sì | sì |
| 77 | Profondità del vibrato | sì | sì |
| 79 | Quantità dell'inviluppo del filtro (da 0 al doppio) | sì | sì |
| 102..105 | XA347: attack, decay, sustain, release del solo inviluppo del filtro | | sì |

Più volume (7), pan (10), expression (11), sustain (64), riverbero (91), chorus (93), pitch bend e aftertouch. Per l'SMK-37 o un altro controller basta assegnare questi numeri alle manopole e ai fader.

A schermo si chiama **XA**, con una schermata d'avvio animata (la X analogica e la A digitale che si incrociano, "by Luxman", "Powered by Claude"). Il file da installare è `fm1xa.fwsc`, l'identità del pacchetto `FM-1_760`.

---

# FM1-LA

Firmware alternativo per la **M-VAVE FM-1** che la trasforma in un sintetizzatore a **sintesi LA (Linear Arithmetic)**, nello stile del Roland D-50: brevi attacchi PCM uniti a parti sintetiche, due toni per patch, chorus e riverbero.

È un fork di [FM1-GM](https://github.com/jartificer/fm1-gm) (GPL-3.0), di cui mantiene tutto quanto riguarda la macchina: tastiera, manopole, LED, schermo, sequencer a 16 tracce, MIDI USB e TRS, salvataggio dei brani, installer e procedura di recupero. Cambia solo il motore sonoro: il program change, al posto dei suoni General MIDI, sceglie una delle 128 patch LA.

## Il motore

- **Patch**: uno o due **toni** (upper e lower), in modo WHOLE (solo l'upper), DUAL (entrambi su ogni tasto, scordati tra loro e allargati nello stereo) o SPLIT (il lower sotto il punto di split).
- **Tono**: due **partial** in una delle sette **strutture** del D-50 (S+S, S+S ring, P+S, P+S ring, S+P ring, P+P, P+P ring), più un inviluppo di pitch e due LFO (vibrato, e un secondo per PWM, filtro e tremolo).
- **Partial SYNTH**: dente di sega o impulso a larghezza variabile, a banda limitata (polyBLEP), con un **TVF** (passa-basso risonante con inviluppo a cinque stadi, key follow, velocity e LFO) e un **TVA** a cinque stadi.
- **Partial PCM**: un campione (attacco one-shot o loop) oppure una forma d'onda ciclica (otto copie a banda limitata, una per ottava). Come sull'originale, i partial PCM non passano dal filtro.
- **Ring modulator**: nelle strutture "ring", al posto del secondo partial c'è il prodotto dei due partial.
- **Effetti**: chorus stereo e riverbero sul mix, con mandata per patch (CC93 e CC91 per canale).
- **Batteria**: kit sintetizzato sul canale 10 (mappa GM, note 35..81).
- **Polifonia**: fino a 24 voci (16 di default, si regola dalla voce POLY in SETUP). Una patch DUAL usa due voci per nota. Quando la CPU è sotto carico il motore passa in ECO (niente chorus e oscillatori più semplici) invece di tagliare le note.

### Il banco PCM

Tutti i suoni sono **generati da zero** da `tools/gen_la_pcm.py`, senza campioni presi da altri strumenti: 22 attacchi e loop (corde Karplus-Strong, martelletto, tine, barre e campane modali, fiato, chiff, archetto, ottoni, voce "ah", rumori) e 12 forme d'onda cicliche (organo, vox, ooh, spectrum, digital, glassy...). Sono salvati in μ-law a 8 bit e occupano circa 340 KB di flash, meno della wavetable di FM1-GM.

## Le 128 patch

| Pads | 1 Glass Horizon, 2 Velvet Dusk, 3 Silver Mist, 4 Nocturne, 5 Warm Analog, 6 Halo Sweep, 7 Dream Strata, 8 PWM Haze |
| Strings | 9 LA Strings, 10 Chamber Bows, 11 Slow Strings, 12 Pizz Garden, 13 Tremolo Bows, 14 Octave Strings, 15 Synth Strings, 16 Cello Solo |
| Brass | 17 Bright Brass, 18 Soft Horns, 19 Stab Brass, 20 Brass Swell, 21 Trumpet Lead, 22 Fanfare, 23 Low Brass, 24 Brass Pad |
| Keys | 25 LA Piano, 26 Tine EP, 27 Glass EP, 28 Clav Pluck, 29 Harpsi Mix, 30 Pianet, 31 Digi Keys, 32 Toy Piano |
| Bells | 33 Crystal Bells, 34 Tubular, 35 Music Box, 36 Vibe Bars, 37 Marimba, 38 Kalimba, 39 Glass Chimes, 40 Gamelan |
| Leads | 41 Square Lead, 42 Saw Lead, 43 Reso Lead, 44 Whistle Lead, 45 Fifth Lead, 46 Vox Lead, 47 Wah Lead, 48 PWM Lead |
| Bass | 49 Fretless LA, 50 Slap LA, 51 Synth Bass, 52 Reso Bass, 53 Pluck Bass, 54 Sub Bass, 55 Pick Bass, 56 Digital Bass |
| Voices | 57 Ah Choir, 58 Ooh Choir, 59 Breath Voice, 60 Vox Pad, 61 Spirit Voice, 62 Airy Chorus, 63 Whisper, 64 Choir Bells |
| Organ | 65 Drawbars, 66 Perc Organ, 67 Church Pipe, 68 Reed Organ, 69 Combo Organ, 70 Rock Organ, 71 Theatre, 72 Accordion LA |
| Plucked | 73 Nylon Gtr, 74 Steel Pluck, 75 Koto Dream, 76 Harp LA, 77 Jangle, 78 Dulcimer, 79 Pluck Pad, 80 Muted Pluck |
| Winds | 81 Flute LA, 82 Pan Flute, 83 Shakuhachi, 84 Clarinet, 85 Oboe, 86 Recorder, 87 Ocarina, 88 Wind Ensemble |
| Atmos | 89 Wind Sweep, 90 Ice Field, 91 Deep Space, 92 Ocean Air, 93 Steam Pad, 94 Shimmer, 95 Night Rain, 96 Aurora |
| Digital | 97 Spectrum, 98 Bit Glass, 99 Formant Wave, 100 Prime Tones, 101 Ring Tones, 102 Hollow Wave, 103 Cyber Pad, 104 Ring Pad |
| Splits | 105 Bass + Piano, 106 Bass + Strings, 107 Bass + Brass, 108 Bass + Pad, 109 Bass + EP, 110 Bass + Lead, 111 Pad + Bells, 112 Choir + Flute |
| Hits | 113 Ensemble Hit, 114 Metal Hit, 115 Poly Stab, 116 Rise Hit, 117 Noise Hit, 118 Impact, 119 Bell Hit, 120 Chord Stab |
| SFX | 121 Gale, 122 Laser, 123 Bubbles, 124 Sci-Fi Beep, 125 Riser, 126 Siren, 127 Machine, 128 Space Drop |

Tutte le patch e i loro nomi sono originali. I livelli sono bilanciati in automatico (`tools/la_level.py`).

## Compilare

**Test e simulatore (qualsiasi computer, C e Python 3 con Pillow):** `tests/run_tests.sh`

**Pacchetto per la FM-1 (`build/fm1xa.fwsc`)** con il toolchain JieLi e l'SDK AC79, come in [BUILDING.md](BUILDING.md). Il modo più semplice: carica questa cartella in un tuo repository GitHub. La GitHub Action (`.github/workflows/build.yml`) scarica toolchain e SDK, compila, fa girare i test e pubblica `fm1xa.fwsc` come artifact della build.

Identità del pacchetto: `FM-1_760` (release: `FM-1_76XXYY`).

## Installare

Come per FM1-GM: dalla pagina `web/index.html` (servita via http, con Chrome o Edge e WebMIDI) oppure con `python3 tools/fm1_install.py build/fm1xa.fwsc`. Prima di installare tieni a portata di mano il firmware originale M-VAVE e leggi la procedura di recupero di FM1-GM (tenendo premuti OCT- e OCT+ per 5 secondi si entra in modalità update).

**Stato:** il motore e l'intera app passano tutti i test sul simulatore, ma FM1-LA **non è ancora stato provato su una FM-1 reale**.

## Modificare le patch

Le patch sono scritte in Python, in modo leggibile, in `tools/gen_la_patches.py`. Dopo averle modificate lancia `python3 tools/la_level.py` per ribilanciare i volumi. `build/host/la_demo OUT.wav 0 8 16` registra le patch indicate.

## Licenza

GPL-3.0-only, come FM1-GM, Felucca, X0X e FoMni su cui si basa. Vedi [LICENSING.md](LICENSING.md). Non affiliato con Roland né con M-VAVE. Il README originale di FM1-GM è in [README.FM1-GM.md](README.FM1-GM.md).
