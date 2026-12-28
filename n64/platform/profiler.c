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

/* Chi chiama memcpy/memset (--wrap): byte totali per indirizzo di chiamata. */
#define NCALL 48
static struct { uint32_t ra; uint32_t bytes; } call[NCALL];
void *__real_memcpy(void *d, const void *s, size_t n);
void *__real_memset(void *d, int c, size_t n);
static void account(void *ra, size_t n){
    for(int i=0;i<NCALL;i++){
        if(!call[i].ra) call[i].ra = (uint32_t)ra;
        if(call[i].ra == (uint32_t)ra){ call[i].bytes += n; return; }
    }
}
void *__wrap_memcpy(void *d, const void *s, size_t n){
    if(running) account(__builtin_return_address(0), n);
    return __real_memcpy(d, s, n);
}
void *__wrap_memset(void *d, int c, size_t n){
    if(running) account(__builtin_return_address(0), n);
    return __real_memset(d, c, n);
}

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
    count = 0; memset(call, 0, sizeof(call)); running = 1;
    if(!timer) timer = new_timer(TICKS_PER_SECOND / HZ, TF_CONTINUOUS, tick);
}
int dr_prof_percent(void){ return running ? count * 100 / NSAMP : -1; }

/* Chiamata dal video a ogni fotogramma: a raccolta finita mostra il rapporto. */
void dr_prof_frame(rdpq_font_t *font){
    extern volatile uint64_t dr_visible_ms;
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
    for(int i=0; i<nfunc && i<11; i++)
        rdpq_text_printf(NULL, 1, 24, 42 + i*11, "%4.1f%% %s", func[i].n * 100.0f / total, func[i].name);
    rdpq_text_printf(NULL, 1, 24, 168, "copie/azzeramenti, KB totali:");
    for(int k=0;k<5;k++){
        int best = 0;
        for(int i=1;i<NCALL;i++) if(call[i].bytes > call[best].bytes) best = i;
        if(!call[best].bytes) break;
        resolve(call[best].ra - 8);        /* l'istruzione di chiamata */
        rdpq_text_printf(NULL, 1, 24, 179 + k*11, "%6lu %s", (unsigned long)(call[best].bytes/1024), found);
        call[best].bytes = 0;
    }
    rdpq_detach_wait();
    display_show(fb);
    while(1){
        joypad_poll();
        if(joypad_get_buttons_pressed(JOYPAD_PORT_1).a) break;
        dr_visible_ms = get_ticks_ms();        /* per il guardiano */
        wait_ms(20);
    }
}
