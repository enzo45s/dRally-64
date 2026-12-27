#include <libdragon.h>
#include <system.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int drally_main(int argc, char *argv[]);

/* Diagnostica: ultimi messaggi, contatori e guardiano dello schermo nero. */
static char last[1600]; static int used;
volatile unsigned dr_frames, dr_polls;
volatile uint64_t dr_visible_ms;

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
    assertf(0, "%s\nframe=%u letture pad=%u PC=%08lx\n%s",
            why, dr_frames, dr_polls, (unsigned long)pc, tail);
}

static void watchdog(int ovfl){
    if(get_ticks_ms() - dr_visible_ms > 30000) dr_dump("Schermo nero da 30 s", C0_EPC());
}

void __wrap_exit(int code){ dr_dump("Il gioco e' uscito", 0); while(1){} }

static void boot_screen(void){
    static const char *files[] = { "ENGINE.BPA","IBFILES.BPA","MENU.BPA","MUSICS.BPA",
        "TR0.BPA","TR1.BPA","TR2.BPA","TR3.BPA","TR4.BPA","TR5.BPA","TR6.BPA","TR7.BPA",
        "TR8.BPA","TR9.BPA","CINEM/SANIM.HAF","CINEM/ENDANI.HAF","CINEM/ENDANI0.HAF" };
    console_init(); console_set_render_mode(RENDER_MANUAL);
    console_clear();
    printf("dRally N64 - diagnostica 6\n\n");
    int missing = 0;
    for(int i=0;i<17;i++){
        char path[64]; snprintf(path, sizeof(path), "rom:/%s", files[i]);
        FILE *f = fopen(path, "rb"); long n = -1;
        if(f){ fseek(f, 0, SEEK_END); n = ftell(f); fclose(f); } else missing++;
        printf("%-18s %ld\n", files[i], n);
    }
    printf("\nmancanti: %d\nPremi A per avviare il gioco.\n", missing);
    console_render();
    while(1){ joypad_poll(); if(joypad_get_buttons_pressed(JOYPAD_PORT_1).a) break; wait_ms(20); }
    console_clear(); printf("Avvio..."); console_render(); wait_ms(500);
    console_close();
}

int main(void){
    debug_init_isviewer(); debug_init_usblog();
    assertf(is_memory_expanded(), "Serve l'Expansion Pak.");
    assertf(dfs_init(DFS_DEFAULT_LOCATION) == DFS_ESUCCESS, "DragonFS non trovato.");
    joypad_init();
    boot_screen();
    static stdio_t out = { .stdout_write = keep_out };
    hook_stdio_calls(&out);
    /* Come sul PC: divisione per zero e simili danno inf/NaN senza fermare tutto. */
    C1_WRITE_FCR31(C1_FCR31() & ~(0x1Fu << 7));
    timer_init();
    dr_visible_ms = get_ticks_ms();
    new_timer(TICKS_FROM_MS(1000), TF_CONTINUOUS, watchdog);
    drally_main(0, NULL);
    dr_dump("main terminato", 0);
}
