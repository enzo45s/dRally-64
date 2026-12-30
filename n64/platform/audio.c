/* Effetti sonori: il gioco tiene lo stato dei suoi canali (campione, tono,
 * volume, posizione stereo) e qui lo si gira al mixer di libdragon, che missa
 * sull'RSP. Il mixer software originale (sound_cb.c) non viene eseguito.
 * La musica usa il sequencer originale (sound_thread*.c), chiamato a tempo dal
 * mixer; i suoi campioni arrivano dalla ROM (musrom.c). */
#include <libdragon.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <malloc.h>

/* stato del motore originale (sound*.c) */
typedef struct __attribute__((packed)) {
    uint8_t *start_p, *end_p, *loopstart_p, *loopend_p; uint8_t flags;
} sampledata_t;
typedef struct __attribute__((packed)) {
    int n_samples, n_msx_samples, n_sfx_samples;
    uint8_t *header_alloc, *data_alloc, *write_p;
    sampledata_t *samples; int *samples_volume, *samples_frequency;
} samplelib_t;
typedef struct __attribute__((packed)) { int type, channels, samples; uint8_t *data; uint32_t size; } sound_mod_t;
typedef struct __attribute__((packed)) { int channels; sound_mod_t msx, sfx; } sound_t;
extern samplelib_t SampleLib;
extern sound_t Sound;
extern uint8_t SOUND_PLAYING, SOUND_LOADED;
extern void (*AUDIO_DATA_CB)(void);            /* un passo del sequencer */
extern double s3m_TickDuration_s;
int dr_mus_count(void);
void dr_mus_info(int i, int *len, int *loop, int *mode);
void dr_mus_fetch(int i, int pos, int8_t *dst, int n);
extern uint16_t ___688d0h_sample_id[32];
extern uint32_t ___68910h_offset[32], ___68990h[32], ___68a10h[32], ___68a90h[32], ___68bb0h[32];

#define OUT_HZ   22050      /* la frequenza per cui sono calcolati i toni */
#define NCH      32          /* fino a 16 di musica + 14 di effetti */
#define MAX_HZ   96000.0f

/* I campioni stanno sulla ROM (musrom.c). Al caricamento si copiano in un unico
 * blocco di RAM, che il coprocessore audio legge da solo (waveform.mem): in
 * gara tutti, nei menu solo una parte. Quelli che restano fuori si leggono dalla
 * ROM mentre suonano. len = campioni propri, wave.len aggiunge il ritorno del
 * ping-pong. */
typedef struct { waveform_t wave; int len, id; char name[12]; } sfx_t;
#define CACHE_MENU (64*1024)
#define MARGINE    (300*1024)             /* RAM comune da lasciare libera */
#define RISERVA_ZONA (128*1024)           /* e nella zona del gioco */
#define NSFX 160
static sfx_t sfx[NSFX];
static int8_t *blocco, *blocco_zona;   /* memoria comune e zona del gioco */
void *dr_zona_alloc(size_t);
int dr_zona_free(void *);
void dr_zona_stato(unsigned *, unsigned *);
static int nsfx, open_;
uint32_t dr_audio_ticks;                      /* tempo CPU speso per l'audio */
unsigned dr_audio_vuoti, dr_audio_pausa_ms;   /* diagnostica: coda vuota, pausa massima */
/* caricamento della gara: pausa massima con la musica dei menu, durata del
 * cambio di musica */
unsigned dr_carico_pausa_ms, dr_carico_cambio_ms;
static uint32_t cambio_da;
void dr_carico(int passo){
    if(passo == 0) dr_audio_pausa_ms = 0;
    else if(passo == 1){ dr_carico_pausa_ms = dr_audio_pausa_ms; cambio_da = get_ticks_ms(); }
    else dr_carico_cambio_ms = get_ticks_ms() - cambio_da;
}
unsigned dr_audio_ram_kb, dr_audio_rom;       /* campioni in RAM (KB), rimasti su ROM */

/* campioni propri [pos, pos+n) */
static void get(sfx_t *s, int pos, int8_t *dst, int n){
    dr_mus_fetch(s->id, pos, dst, n);
}

/* n campioni della forma d'onda a partire da wpos */
static void wave_fill(sfx_t *s, int8_t *dst, int wpos, int n){
    if(wpos < s->len){                              /* andata */
        int k = s->len - wpos < n ? s->len - wpos : n;
        get(s, wpos, dst, k);
        dst += k; wpos += k; n -= k;
    }
    if(n > 0 && wpos < s->wave.len){                /* ritorno del ping-pong */
        int k = s->wave.len - wpos < n ? s->wave.len - wpos : n;
        get(s, 2*s->len - wpos - k, dst, k);
        for(int a=0, b=k-1; a<b; a++, b--){ int8_t t = dst[a]; dst[a] = dst[b]; dst[b] = t; }
        dst += k; n -= k;
    }
    if(n > 0) memset(dst, 0, n);
}

/* Il buffer del mixer e' circolare: un blocco che scavalca la fine puo' essere
 * lungo al massimo quanto il suo margine (128). Si scrive passando dalla cache,
 * molto piu' veloce delle scritture byte per byte in memoria diretta. */
#define PEZZO 128
uint32_t dr_rom_ticks;                        /* di cui per leggere dalla ROM */
static void wave_read(void *ctx, samplebuffer_t *sbuf, int wpos, int wlen, bool seeking){
    uint32_t t0 = TICKS_READ();
    while(wlen > 0){
        int n = wlen > PEZZO ? PEZZO : wlen;
        int8_t *dst = CachedAddr(samplebuffer_append(sbuf, n));
        wave_fill(ctx, dst, wpos, n);
        data_cache_hit_writeback_invalidate(dst, n);
        wpos += n; wlen -= n;
    }
    dr_rom_ticks += TICKS_DISTANCE(t0, TICKS_READ());
}

/* n byte (al massimo 1024) di MUSICS.BPA, via DMA */
const uint8_t *dr_rom_get(uint32_t off, int n){
    static uint32_t base;
    static uint8_t tmp[1040] __attribute__((aligned(16)));
    if(!base) base = dfs_rom_addr("MUSICS.BPA");
    int skew = (base + off) & 1, tot = (skew + n + 1) & ~1;
    data_cache_hit_writeback_invalidate(tmp, (tot + 15) & ~15);
    dma_read(tmp, base + off - skew, tot);
    return tmp + skew;
}

static void apply(void);
static float voll[NCH], volr[NCH], freq[NCH];   /* ultimi valori passati al mixer */

static void vuoto(void *ctx, samplebuffer_t *sbuf, int wpos, int wlen, bool seeking){
    while(wlen > 0){
        int n = wlen > PEZZO ? PEZZO : wlen;
        memset(samplebuffer_append(sbuf, n), 0, n);
        wlen -= n;
    }
}

/* evento del mixer: il sequencer avanza al campione esatto */
static int tick(void *ctx){
    if(SOUND_PLAYING && SOUND_LOADED && Sound.msx.data && nsfx){
        AUDIO_DATA_CB();
        apply();
        static double acc;              /* i decimali si accumulano, come nell'originale */
        acc += audio_get_frequency() * s3m_TickDuration_s;
        int d = (int)acc;
        acc -= d;
        return d > 64 ? d : 64;
    }
    return audio_get_frequency() / 50;
}

void dr_audio_open(void){
    if(open_) return;
    audio_init(OUT_HZ, AUDIO_INIT_LATENCY_MS(120));
    mixer_init(NCH);
    for(int i=0;i<NCH;i++) mixer_ch_set_limits(i, 8, MAX_HZ, 0);
    /* il mixer alloca il buffer di un canale alla prima nota e non lo libera
     * piu': lo si fa subito, in fondo alla memoria, e non a meta' di una gara */
    static waveform_t zitto = { .name = "zitto", .bits = 8, .channels = 1,
                                .frequency = OUT_HZ, .len = 1024, .read = vuoto };
    for(int i=0;i<NCH;i++){
        if(i < 24){ mixer_ch_play(i, &zitto); mixer_ch_stop(i); }   /* 4 KB l'uno */
        freq[i] = -1;
    }
    mixer_add_event(0, tick, NULL);
    open_ = 1;
}

void dr_audio_unload(void){
    if(!open_ || !nsfx) return;
    for(int i=0;i<NCH;i++){ mixer_ch_stop(i); freq[i] = -1; }
    rspq_highpri_sync();                /* l'RSP non deve piu' leggere i campioni */
    rspq_wait();
    free(blocco); blocco = NULL;
    if(blocco_zona) dr_zona_free(blocco_zona);
    blocco_zona = NULL; nsfx = 0;
    dr_audio_ram_kb = dr_audio_rom = 0;
}

/* byte occupati in RAM: i campioni (col ritorno del ping-pong) piu' i 64 che il
 * mixer legge oltre la fine */
static int ingombro(sfx_t *s){ return (s->wave.len + MIXER_LOOP_OVERREAD + 15) & ~15; }

static void in_ram(sfx_t *s, int8_t *dst){
    int len = s->wave.len, loop = s->wave.loop_len;
    wave_fill(s, dst, 0, len);
    for(int k=0; k<MIXER_LOOP_OVERREAD; k++)
        dst[len+k] = loop ? dst[len - loop + k % loop] : 0;
    s->wave.mem = dst;
    s->wave.read = NULL;
}

static void riempi(void){
    int dr_in_race_memory(void);
    int tot = 0;
    for(int i=0;i<nsfx;i++) if(sfx[i].len) tot += ingombro(&sfx[i]);
    int posto = CACHE_MENU;
    if(dr_in_race_memory()){
        heap_stats_t h; sys_get_heap_stats(&h);
        posto = h.total - h.used - MARGINE;
    }
    if(posto > tot) posto = tot;
    while(posto >= 32*1024 && !(blocco = memalign(16, posto))) posto -= 32*1024;
    if(!blocco) posto = 0;
    /* Quando si caricano i suoni di gara lo schermo dei menu occupa ancora
     * 1,2 MB: cio' che non sta nella memoria comune va nella zona del gioco. */
    int in_zona = 0;
    if(dr_in_race_memory() && tot > posto){
        unsigned libera, maggiore;
        dr_zona_stato(&libera, &maggiore);
        in_zona = tot - posto;
        if(in_zona > (int)maggiore - RISERVA_ZONA) in_zona = (int)maggiore - RISERVA_ZONA;
        if(in_zona < 32*1024 || !(blocco_zona = dr_zona_alloc(in_zona))) in_zona = 0;
    }
    int usati = 0, usati_zona = 0;
    /* prima gli anelli (motori, strumenti tenuti), poi i corti, poi il resto */
    for(int giro=0; giro<3; giro++)
        for(int i=0;i<nsfx;i++){
            sfx_t *s = &sfx[i];
            if(s->wave.mem || !s->len) continue;
            if(giro == 0 && (!s->wave.loop_len || s->len > 20000)) continue;
            if(giro == 1 && s->len > 4096) continue;
            int n = ingombro(s);
            int8_t *dst;
            if(n <= posto - usati){ dst = blocco + usati; usati += n; }
            else if(n <= in_zona - usati_zona){ dst = blocco_zona + usati_zona; usati_zona += n; }
            else continue;
            in_ram(s, dst);
            data_cache_hit_writeback(dst, n);
        }
    usati += usati_zona;
    dr_audio_ram_kb = usati / 1024;
    for(int i=0;i<nsfx;i++) if(sfx[i].len && !sfx[i].wave.mem) dr_audio_rom++;
}

/* Chiamata dopo il caricamento: una forma d'onda per campione, nello stesso
 * ordine della libreria del gioco. Il ping-pong diventa un anello andata e
 * ritorno. */
void dr_audio_load(void){
    if(!open_) return;
    dr_audio_unload();
    int n = dr_mus_count();
    if(n > NSFX) n = NSFX;
    memset(sfx, 0, sizeof(sfx));
    for(int i=0;i<n;i++){
        int len, loop, mode;
        dr_mus_info(i, &len, &loop, &mode);
        if(len <= 0 || loop < 0 || loop > len){ len = 0; loop = 0; mode = 0; }
        int extra = mode >= 2 ? loop : 0;
        sfx_t *s = &sfx[i];
        s->id = i;
        s->len = len;
        snprintf(s->name, sizeof(s->name), "sfx%d", i);
        s->wave.name = s->name;
        s->wave.bits = 8;
        s->wave.channels = 1;
        s->wave.frequency = OUT_HZ;
        s->wave.len = len ? len + extra : 1;
        s->wave.loop_len = loop ? loop + extra : 0;
        s->wave.read = wave_read;
        s->wave.ctx = s;
    }
    nsfx = n;
    riempi();
}

/* volume e stereo come in PCM_processData */
static void set_volume(int ch){
    static const uint8_t pan[16] = {0xff,0xf3,0xe6,0xd8,0xc9,0xb9,0xa8,0x96,0x96,0x84,0x71,0x5d,0x48,0x32,0x1b,0};
    uint32_t v = (uint32_t)(((uint64_t)___68a10h[ch] * ___68bb0h[ch]) >> 16) >> 9;
    if(v > 128) v = 128;
    int n = (___68a90h[ch] >> 12) & 0xf;
    int l, r;
    if(n == 0){ l = 0; r = v; }
    else if(n == 15){ l = v; r = 0; }
    else if(n == 7 || n == 8){ l = r = (v*0x96) >> 8; }
    else { l = (v*pan[16-n]) >> 8; r = (v*pan[n]) >> 8; }
    const float k = 96.0f / (64.0f*256.0f);   /* guadagno delle tabelle originali */
    /* solo se cambia: ogni chiamata costa e ricomincia la rampa */
    if(l*k == voll[ch] && r*k == volr[ch]) return;
    voll[ch] = l*k; volr[ch] = r*k;
    mixer_ch_set_vol(ch, l*k, r*k);
}

/* Riempie tutta la coda. Un solo mixer_try_play si ferma dopo circa 40 ms se
 * l'RSP non ha ancora finito, troppo poco per i menu a 640x480, dove tra una
 * chiamata e l'altra passa di piu': si aspetta l'RSP (pochissimo) e si continua. */
static void feed(void){
    static uint32_t last;
    uint32_t now = get_ticks_ms();
    if(last){
        if(now - last > dr_audio_pausa_ms) dr_audio_pausa_ms = now - last;
        if(audio_get_queued_buffers() == 0) dr_audio_vuoti++;
    }
    last = now;
    /* nei menu (chiamate rade) si riempie tutta la coda; in gara si chiama di
     * continuo e aspettare l'RSP sarebbe tempo perso */
    int dr_in_race(void);
    if(!dr_in_race())
        for(int i=0; i<8 && audio_get_num_buffers() - audio_get_queued_buffers() > 1; i++){
            mixer_try_play();
            rspq_highpri_sync();
        }
    mixer_try_play();
}

/* allinea il mixer allo stato dei canali del gioco */
static void apply(void){
    int n = Sound.channels; if(n > NCH) n = NCH;
    for(int ch=0; ch<NCH; ch++){
        int id = ___688d0h_sample_id[ch];
        if(!SOUND_PLAYING || !nsfx || ch >= n || id == 0xffff){
            if(mixer_ch_playing(ch)) mixer_ch_stop(ch);
            continue;
        }
        if(id){                                 /* nuovo suono richiesto */
            ___688d0h_sample_id[ch] = 0;
            uint32_t off = ___68910h_offset[ch];
            ___68910h_offset[ch] = 0;
            if(id > nsfx){ mixer_ch_stop(ch); continue; }
            sfx_t *s = &sfx[id-1];
            if(off >= (uint32_t)s->wave.len){
                if(!s->wave.loop_len){ mixer_ch_stop(ch); continue; }
                off = s->wave.len - s->wave.loop_len + (off - s->wave.len) % s->wave.loop_len;
            }
            mixer_ch_play(ch, &s->wave);
            freq[ch] = -1; voll[ch] = -1;
            if(off) mixer_ch_set_pos(ch, off);
        }
        if(!mixer_ch_playing(ch)) continue;
        float hz = ___68990h[ch] * (float)OUT_HZ / 65536.0f;
        if(hz > MAX_HZ) hz = MAX_HZ;
        float f = hz < 1 ? 1 : hz;
        if(f != freq[ch]){ freq[ch] = f; mixer_ch_set_freq(ch, f); }
        if(hz >= 1) set_volume(ch);
        else if(voll[ch] || volr[ch]){ voll[ch] = volr[ch] = 0; mixer_ch_set_vol(ch, 0, 0); }
    }
}

/* Da chiamare spesso: applica i comandi del gioco e produce audio. Il gioco la
 * chiama anche migliaia di volte al secondo: basta lavorare ogni 4 ms. */
void dr_audio_update(void){
    if(!open_) return;
    static uint32_t last;
    uint32_t t = TICKS_READ();
    if(TICKS_DISTANCE(last, t) < TICKS_FROM_MS(4)) return;
    last = t;
    apply();
    feed();
    dr_audio_ticks += TICKS_DISTANCE(t, TICKS_READ());
}
