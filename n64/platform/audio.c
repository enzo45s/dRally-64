/* Effetti sonori: il gioco tiene lo stato dei suoi canali (campione, tono,
 * volume, posizione stereo) e qui lo si gira al mixer di libdragon, che missa
 * sull'RSP. Il mixer software originale (sound_cb.c) non viene eseguito.
 * La musica usa il sequencer originale (sound_thread*.c), chiamato a tempo dal
 * mixer; i suoi campioni arrivano dalla ROM (musrom.c). */
#include <libdragon.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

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

/* I campioni si leggono dalla ROM (musrom.c); quelli che suonano in
 * continuazione si tengono in RAM, fino a un tetto. len = campioni propri,
 * wave.len aggiunge il ritorno del ping-pong. */
typedef struct { waveform_t wave; int8_t *ram; int len, id; char name[12]; } sfx_t;
#define CACHE (160*1024)
static sfx_t *sfx;
static int nsfx, open_;
uint32_t dr_audio_ticks;                      /* tempo CPU speso per l'audio */
unsigned dr_audio_vuoti, dr_audio_pausa_ms;   /* diagnostica: coda vuota, pausa massima */

/* campioni propri [pos, pos+n) */
static void get(sfx_t *s, int pos, int8_t *dst, int n){
    if(s->ram) memcpy(dst, s->ram + pos, n);
    else dr_mus_fetch(s->id, pos, dst, n);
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
static void wave_read(void *ctx, samplebuffer_t *sbuf, int wpos, int wlen, bool seeking){
    while(wlen > 0){
        int n = wlen > PEZZO ? PEZZO : wlen;
        int8_t *dst = CachedAddr(samplebuffer_append(sbuf, n));
        wave_fill(ctx, dst, wpos, n);
        data_cache_hit_writeback_invalidate(dst, n);
        wpos += n; wlen -= n;
    }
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

/* evento del mixer: il sequencer avanza al campione esatto */
static int tick(void *ctx){
    if(SOUND_PLAYING && SOUND_LOADED && Sound.msx.data && sfx){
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
    mixer_add_event(0, tick, NULL);
    open_ = 1;
}

void dr_audio_unload(void){
    if(!open_ || !sfx) return;
    for(int i=0;i<NCH;i++) mixer_ch_stop(i);
    rspq_wait();                        /* l'RSP non deve piu' leggere i buffer */
    for(int i=0;i<nsfx;i++) free(sfx[i].ram);
    free(sfx); sfx = NULL; nsfx = 0;
}

/* Chiamata dopo il caricamento: una forma d'onda per campione, nello stesso
 * ordine della libreria del gioco. Il ping-pong diventa un anello andata e
 * ritorno. */
void dr_audio_load(void){
    if(!open_) return;
    dr_audio_unload();
    nsfx = dr_mus_count();
    sfx = calloc(nsfx, sizeof(*sfx));
    for(int i=0;i<nsfx;i++){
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
    /* in RAM prima gli anelli (motori, strumenti tenuti), poi i suoni corti */
    int resta = CACHE;
    for(int giro=0; giro<2; giro++)
        for(int i=0;i<nsfx;i++){
            sfx_t *s = &sfx[i];
            if(s->ram || !s->len || s->len > resta) continue;
            if(giro == 0 ? !s->wave.loop_len || s->len > 20000 : s->len > 4096) continue;
            if(!(s->ram = malloc(s->len))) continue;
            dr_mus_fetch(i, 0, s->ram, s->len);
            resta -= s->len;
        }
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
        if(!SOUND_PLAYING || !sfx || ch >= n || id == 0xffff){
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
            if(off) mixer_ch_set_pos(ch, off);
        }
        if(!mixer_ch_playing(ch)) continue;
        float hz = ___68990h[ch] * (float)OUT_HZ / 65536.0f;
        if(hz > MAX_HZ) hz = MAX_HZ;
        mixer_ch_set_freq(ch, hz < 1 ? 1 : hz);
        set_volume(ch);
        if(hz < 1) mixer_ch_set_vol(ch, 0, 0);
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
