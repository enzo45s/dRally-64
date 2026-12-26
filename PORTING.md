# Port di dRally su Nintendo 64 (libdragon)

## Stato
| Verifica | Esito |
|---|---|
| Build PC (Linux, gcc e clang) senza multiplayer | compila |
| 298 oggetti di gioco con mips64-elf-gcc (libdragon) | compilano, **non linkati** |
| ROM `n64/endian_test` | compila, da provare su N64 |
| Gioco eseguito con gli asset | **mai provato** |
| Gioco eseguito su N64 | **non ancora possibile** |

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

## Esclusi dal controllo N64 (da scrivere o sostituire)
`drally_linux_c.c` (video), `system_linux_c.c`, `events.c`, `keyboard.c` (input),
`draudio.c`, `sound.c`, `sound_api.c`, `sound_thread.c` (audio), rete e multiplayer.
`SDL_GetTicks` e' solo dichiarata. `n64/compat/SDL2/SDL.h` e' un segnaposto.
Nota: `sound_api.c` contiene la conversione big-endian di S3M/XM, da riusare.

## Rischi endianness ancora aperti
- `python3 n64/endian_audit.py`: 25 cast a puntatore nativo da controllare.
- Lo script e' euristico: non vede dati raggiunti tramite puntatori.
- Il codice originale ha gia' molti `SDL_SwapLE*` al caricamento dei file:
  mai aggiungere `D()` su un dato gia' convertito.
- 31 avvisi `int*`/`uint32_t*` (stessa dimensione) in `n64/check.sh`.
- Salvataggi e configurazione: da verificare con file creati su PC.

## Decisioni (benchmark su N64 reale, 8 MB)
- Disegno a 8 bit di dRally, RDP solo per presentare (320x200: 3,2 ms; 640x480: 12,1 ms).
- Mixer RSP di libdragon (S3M da convertire o riprodurre tramite canali del mixer).
- Expansion Pak richiesta.

## Tappe
1. Verificare la build di riferimento sul Mac e il test endian sul N64.
2. `n64/platform`: video, input, tempo, file (DragonFS). Obiettivo: primo link.
3. Prima schermata di menu, senza audio.
4. Una gara; misurare logica e disegno.
5. Audio. 6. Salvataggi.

## Licenza
dRally e' MIT, ma deriva dal reverse engineering di Death Rally: non pubblicare
ROM o asset, e chiarire i diritti prima di pubblicare i sorgenti.
