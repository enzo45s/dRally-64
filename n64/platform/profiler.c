/* Profiler a campionamento: un timer registra dove si trova la CPU; dopo
 * ~10 s mostra le funzioni con piu' campioni. C sinistra in gara. */
#include <libdragon.h>
#include <stdlib.h>
#include <string.h>

#define NSAMP 8000
#define HZ    797          /* primo, per non sincronizzarsi col gioco */
#define NFUNC 192

static uint32_t samples[NSAMP];
static volatile int count, running;
static timer_link_t *timer;

typedef struct { char name[30]; int n; } entry_t;
static entry_t func[NFUNC];
static int nfunc, total, other;
static char found[30];

static void tick(int ovfl){
    if(running && count < NSAMP) samples[count++] = C0_EPC();
}
static int by_addr(const void *a, const void *b){
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}
static int by_count(const void *a, const void *b){
    return ((const entry_t *)b)->n - ((const entry_t *)a)->n;
}
/* con le funzioni inline arrivano piu' voci: l'ultima e' la funzione vera */
static void name_cb(void *arg, backtrace_frame_t *f){
    snprintf(found, sizeof(found), "%s", f->func);
}
static void resolve(uint32_t pc){
    /* La tabella contiene solo chiamate e istruzioni che possono dare errore:
     * si avanza fino alla prima nota, di norma nella stessa funzione. */
    for(int k=0; k<64; k++){
        void *p = (void *)(pc + 4*k);
        strcpy(found, "???");
        backtrace_symbols_cb(&p, 1, 0, name_cb, NULL);
        if(strcmp(found, "???")) break;
    }
}
static void add(uint32_t pc, int n){
    resolve(pc);
    for(int i=0;i<nfunc;i++) if(!strcmp(func[i].name, found)){ func[i].n += n; return; }
    if(nfunc == NFUNC){ other += n; return; }
    strcpy(func[nfunc].name, found); func[nfunc++].n = n;
}

void dr_prof_toggle(void){
    if(running){ running = 0; return; }        /* seconda pressione: annulla */
    count = 0; running = 1;
    if(!timer) timer = new_timer(TICKS_PER_SECOND / HZ, TF_CONTINUOUS, tick);
}
int dr_prof_percent(void){ return running ? count * 100 / NSAMP : -1; }

/* Chiamata dal video a ogni fotogramma: a raccolta finita mostra il rapporto. */
void dr_prof_frame(rdpq_font_t *font){
    extern volatile uint64_t dr_visible_ms; extern volatile int dr_black;
    if(!running || count < NSAMP) return;
    running = 0;
    total = count; nfunc = 0; other = 0;
    qsort(samples, total, sizeof(samples[0]), by_addr);
    for(int i=0, j; i<total; i=j){
        /* indirizzi vicini (32 byte) si risolvono una volta sola */
        for(j=i+1; j<total && (samples[j]>>5) == (samples[i]>>5); j++);
        add(samples[i], j-i);
    }
    qsort(func, nfunc, sizeof(func[0]), by_count);

    rspq_wait();
    surface_t *fb = display_get();
    rdpq_attach_clear(fb, NULL);
    rdpq_set_mode_standard();
    rdpq_text_printf(NULL, 1, 24, 28, "PROFILO: %d campioni    A = continua", total);
    for(int i=0; i<nfunc && i<16; i++)
        rdpq_text_printf(NULL, 1, 24, 42 + i*11, "%4.1f%% %s", func[i].n * 100.0f / total, func[i].name);
    rdpq_detach_wait();
    display_show(fb);
    while(1){
        joypad_poll();
        if(joypad_get_buttons_pressed(JOYPAD_PORT_1).a) break;
        dr_visible_ms = get_ticks_ms(); dr_black = 0;   /* per il guardiano */
        wait_ms(20);
    }
}
