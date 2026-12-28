# Port di dRally su Nintendo 64 (libdragon)

## Stato
| Verifica | Esito |
|---|---|
| Build PC senza multiplayer | compila (gcc, clang); su Mac funziona (prima dello strato N64) |
| Test endianness su N64 | OK, 0 errori |
| ROM `drally.z64` | si collega; **mai eseguita** |
| Audio | muto |
| Salvataggi e configurazione | in SRAM da 32 KB (logica provata su PC, da verificare su console) |

## Compilare la ROM
1. Copiare gli asset (CINEM/ e *.BPA, nomi maiuscoli) in `n64/filesystem/`.
2. `libdragon make -f Makefile.n64` (oppure `gmake -f Makefile.n64` con `N64_INST`).

## Controller
| | Menu | Gara |
|---|---|---|
| Croce / stick | frecce | sterzo |
| A | invio | acceleratore |
| B | indietro | freno |
| Start | invio | esc |
| Z / R / L | - | mitra / turbo / mine |
| C su/giu | scorre la lettera | C giu: clacson |
| C destra / sinistra | lettera successiva / cancella | - |

Lo strato N64 sta in `n64/platform/` e `n64/compat/`.

## Comandi
Riferimento su Mac (serve SDL2, p.es. `brew install sdl2`):

    make clean && make CC=clang FLAGS=-O2

Poi avviare `./drally_linux` dalla cartella con gli asset (vedi README.md).

Controllo compilazione N64 e test endianness:

    export N64_INST="$HOME/.local/share/libdragon/sdk"
    export N64_GCCPREFIX="$HOME/.local/share/libdragon/toolchain"
    sh n64/check.sh
    gmake -C n64/endian_test     # -> endian_test.z64, deve mostrare OK

## Modifiche fatte
- `endian_le.h`: `D()`, `W()`, `Q()` little-endian anche non allineati.
- `drally.h`: ordine dei byte di `X/H/L` ricavato dal compilatore.
- `menubox_t`: marcata `DR_LE` (inizializzata in C e letta anche con `D()`).
- `race___42824h.c`: tolti due `SDL_SwapLE32(D(..))` (doppia inversione).
- Makefile: multiplayer disattivato, SDL2 trovata con `sdl2-config`.

## Rischi endianness ancora aperti
- `python3 n64/endian_audit.py`: 25 cast a puntatore nativo da controllare.
- Lo script e' euristico: non vede dati raggiunti tramite puntatori.
- Il codice originale ha gia' molti `SDL_SwapLE*` al caricamento dei file:
  mai aggiungere `D()` su un dato gia' convertito.
- 31 avvisi `int*`/`uint32_t*` (stessa dimensione) in `n64/check.sh`.
- Accessi nativi non allineati: su N64 bloccano la console (schermata di errore).
- Salvataggi e configurazione: da verificare con file creati su PC.

## Decisioni (benchmark su N64 reale, 8 MB)
- Disegno a 8 bit di dRally, RDP solo per presentare (320x200: 3,2 ms; 640x480: 12,1 ms).
- Mixer RSP di libdragon (S3M da convertire o riprodurre tramite canali del mixer).
- Expansion Pak richiesta.

## Tappe
1. Verificare la build di riferimento sul Mac e il test endian sul N64.
2. ~~`n64/platform`: video, input, tempo, file; primo link.~~ Fatto.
3. Prima schermata di menu, senza audio.
4. Una gara; misurare logica e disegno.
5. Audio. 6. Salvataggi.

## Licenza
dRally e' MIT, ma deriva dal reverse engineering di Death Rally: non pubblicare
ROM o asset, e chiarire i diritti prima di pubblicare i sorgenti.

## Diagnostica
Schermata iniziale con controllo file (A per partire). Dopo 30 s di schermo nero, o con L+R+Z, compare la schermata di errore con gli ultimi passi. Conservare build/drally.elf.

## Caccia agli accessi non allineati (sul Mac)
    make clean && make CC="clang -fsanitize=alignment" FLAGS="-O1 -g"
    ./drally_linux 2> allineamento.txt      # dalla cartella degli asset
Ogni riga "misaligned address" e' un possibile blocco su N64.

`python3 n64/type_audit.py`: variabili extern con dimensione incoerente (devono restare solo array/byte innocui: 9).

## Salvataggi
SRAM 256 kbit: 8 posti (0x900 byte l'uno, il posto 7 e' il salvataggio rapido) e
`DR.CFG` a 0x4800. Ogni regione ha intestazione e somma di controllo
(`n64/platform/files.c`). La schermata iniziale dice se la SRAM e' rilevata.
