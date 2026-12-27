#include <libdragon.h>
#include <system.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int drally_main(int argc, char *argv[]);
void __real_exit(int code) __attribute__((noreturn));

/* Ultimi messaggi del gioco, mostrati se esce con un errore. */
static char last[1024]; static int used;
static void keep(char *s, unsigned int len){
    for(unsigned i=0;i<len;i++){
        if(used == sizeof(last)-1){ memmove(last, last+512, used-512); used -= 512; }
        last[used++] = s[i]; last[used] = 0;
    }
    debugf("%.*s", (int)len, s);
}
static int keep_out(char *s, unsigned int len){ keep(s, len); return len; }

static void halt(const char *why){
    static char copy[sizeof(last)];
    memcpy(copy, last, sizeof(copy));
    display_close();
    console_init(); console_set_render_mode(RENDER_MANUAL);
    console_clear();
    printf("dRally N64 - %s\n\n%s\n", why, copy);
    console_render();
    while(1){}
}
void __wrap_exit(int code){ halt("uscita del gioco"); }

int main(void){
    debug_init_isviewer(); debug_init_usblog();
    static stdio_t out = { .stdout_write = keep_out };
    hook_stdio_calls(&out);
    if(!is_memory_expanded()) { strcpy(last, "Serve l'Expansion Pak."); halt("errore"); }
    if(dfs_init(DFS_DEFAULT_LOCATION) != DFS_ESUCCESS){ strcpy(last, "DragonFS non trovato."); halt("errore"); }
    joypad_init();
    drally_main(0, NULL);
    halt("fine");
}
