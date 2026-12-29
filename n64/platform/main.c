#include <libdragon.h>
#include <system.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int drally_main(int argc, char *argv[]);

#include "fpu_fix.h"
volatile unsigned dr_fpu_fixes;   /* quante istruzioni sono state corrette */
static exception_handler_t next_handler;

/* Vedi fpu_fix.h. Le eccezioni in un delay slot restano errori visibili. */
static void fpu_handler(exception_t *e){
    if(e->code == EXCEPTION_CODE_FLOATING_POINT && !(e->regs->cr & 0x80000000u)){
        uint64_t fpr[32], out;
        memcpy(fpr, e->regs->fpr, sizeof(fpr));
        int fd = fx_emulate(*(const uint32_t *)e->regs->epc, fpr, &out);
        if(fd >= 0){
            /* libdragon ripristina dal frame solo f0-f19: gli altri vanno scritti subito */
#define HW(n) case n: __asm__ volatile("ldc1 $f" #n ", %0" :: "m"(out)); break;
            switch(fd){
            HW(20) HW(21) HW(22) HW(23) HW(24) HW(25) HW(26) HW(27) HW(28) HW(29) HW(30) HW(31)
            default: e->regs->fpr[fd] = out;
            }
            e->regs->fc31 &= ~(0x3Fu << 12);   /* azzera la causa, o scatta di nuovo */
            e->regs->epc += 4;
            dr_fpu_fixes++;
            return;
        }
    }
    next_handler(e);
}

/* Diagnostica: ultimi messaggi, contatori e guardiano dello schermo nero. */
static char last[1600]; static int used;
volatile unsigned dr_frames, dr_polls;
volatile uint64_t dr_visible_ms;
volatile int dr_black = 1;     /* l'ultimo fotogramma mostrato era nero */

static int keep_out(char *s, unsigned int len){
    for(unsigned i=0;i<len;i++){
        if(used == sizeof(last)-1){ memmove(last, last+800, used-800); used -= 800; }
        last[used++] = s[i]; last[used] = 0;
    }
    debugf("%.*s", (int)len, s);
    return len;
}

void dr_dump(const char *why, uint32_t pc){
    const char *tail = used > 420 ? last + used - 420 : last;
    extern unsigned dr_audio_vuoti, dr_audio_pausa_ms;
    heap_stats_t h; sys_get_heap_stats(&h);
    void dr_zona_stato(unsigned *, unsigned *);
    unsigned zl, zm; dr_zona_stato(&zl, &zm);
    assertf(0, "%s\nRAM libera: %d di %d KB  zona gioco: %u KB (max %u)\naudio: vuoti %u, pausa %u ms\nframe=%u letture pad=%u PC=%08lx\n%s",
            why, (h.total - h.used)/1024, h.total/1024, zl/1024, zm/1024, dr_audio_vuoti, dr_audio_pausa_ms, dr_frames, dr_polls, (unsigned long)pc, tail);
}

static void watchdog(int ovfl){
    /* una schermata ferma in attesa di un tasto (Credits) non ridisegna: conta
     * solo se l'ultimo fotogramma mostrato era davvero nero */
    if(dr_black && get_ticks_ms() - dr_visible_ms > 30000) dr_dump("Schermo nero da 30 s", C0_EPC());
}

void __wrap_exit(int code){ dr_dump("Il gioco e' uscito", 0); while(1){} }

int dr_storage_init(void);

/* Schermata di controllo: di norma non si vede. Compare tenendo premuto Z
 * all'accensione, oppure da sola se manca un file o la SRAM non risponde. */
static void boot_check(void){
    static const char *files[] = { "ENGINE.BPA","IBFILES.BPA","MENU.BPA","MUSICS.BPA",
        "TR0.BPA","TR1.BPA","TR2.BPA","TR3.BPA","TR4.BPA","TR5.BPA","TR6.BPA","TR7.BPA",
        "TR8.BPA","TR9.BPA","CINEM/SANIM.HAF","CINEM/ENDANI.HAF","CINEM/ENDANI0.HAF" };
    int chiesta = 0;
    for(int i=0;i<10;i++){
        wait_ms(20); joypad_poll();
        if(joypad_get_buttons_held(JOYPAD_PORT_1).z) chiesta = 1;
    }
    long n[17]; int missing = 0;
    for(int i=0;i<17;i++){
        char path[64]; snprintf(path, sizeof(path), "rom:/%s", files[i]);
        FILE *f = fopen(path, "rb"); n[i] = -1;
        if(f){ fseek(f, 0, SEEK_END); n[i] = ftell(f); fclose(f); } else missing++;
    }
    int saves = dr_storage_init();     /* serve sempre, schermata o no */
    if(!chiesta && !missing && saves >= 0) return;

    console_init(); console_set_render_mode(RENDER_MANUAL);
    console_clear();
    printf("Death Rally 64 - versione 1.1\n\n");
    for(int i=0;i<17;i++) printf("%-18s %ld\n", files[i], n[i]);
    if(saves < 0) printf("\nSRAM: NON rilevata (niente salvataggi)");
    else printf("\nSRAM: ok, file salvati: %d", saves);
    printf("\nmancanti: %d\nPremi A per avviare il gioco.\n", missing);
    console_render();
    while(1){ joypad_poll(); if(joypad_get_buttons_pressed(JOYPAD_PORT_1).a) break; wait_ms(20); }
    console_clear(); printf("Avvio..."); console_render(); wait_ms(500);
    console_close();
}

unsigned dr_ms(void){ return get_ticks_ms(); }

int main(void){
    debug_init_isviewer(); debug_init_usblog();
    assertf(is_memory_expanded(), "Serve l'Expansion Pak.");
    assertf(dfs_init(DFS_DEFAULT_LOCATION) == DFS_ESUCCESS, "DragonFS non trovato.");
    joypad_init();
    boot_check();
    static stdio_t out = { .stdout_write = keep_out };
    hook_stdio_calls(&out);
    /* Come sul PC: divisione per zero e simili danno inf/NaN senza fermare tutto. */
    C1_WRITE_FCR31(C1_FCR31() & ~(0x1Fu << 7));
    next_handler = register_exception_handler(fpu_handler);
    timer_init();
    dr_visible_ms = get_ticks_ms();
    new_timer(TICKS_FROM_MS(1000), TF_CONTINUOUS, watchdog);
    drally_main(0, NULL);
    dr_dump("main terminato", 0);
}
