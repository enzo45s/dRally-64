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
void dr_mus_info(int i, int *len, int *loop);
void dr_mus_fetch(int i, int pos, int8_t *dst, int n);
extern uint16_t ___688d0h_sample_id[32];
extern uint32_t ___68910h_offset[32], ___68990h[32], ___68a10h[32], ___68a90h[32], ___68bb0h[32];

#define OUT_HZ   22050      /* la frequenza per cui sono calcolati i toni */
#define NCH      32          /* fino a 16 di musica + 14 di effetti */
#define MAX_HZ   96000.0f

/* I campioni restano dove li ha messi il gioco: niente seconda copia in RAM. */
/* mus >= 0: strumento della musica, letto dalla ROM (i corti stanno in RAM) */
typedef struct { waveform_t wave; const uint8_t *pcm; int8_t *ram; int len, mus; char name[12]; } sfx_t;
#define CORTO 2048
static sfx_t *sfx;
static int nsfx, open_;
unsigned dr_audio_vuoti, dr_audio_pausa_ms;   /* diagnostica: coda vuota, pausa massima */

/* n campioni della forma d'onda a partire da wpos, con segno */
static void wave_fill(sfx_t *s, int8_t *dst, int wpos, int n){
    if(s->mus >= 0){
        int k = s->wave.len - wpos;
        if(k > n) k = n;
        if(k < 0) k = 0;
        if(s->ram) memcpy(dst, s->ram + wpos, k);
        else if(k) dr_mus_fetch(s->mus, wpos, dst, k);
        memset(dst + k, 0, n - k);
        return;
    }
    for(int k=0;k<n;k++){
        int i = wpos + k;
        if(i >= s->wave.len){ dst[k] = 0; continue; }
        if(i >= s->len) i = 2*s->len - 1 - i;       /* ritorno del ping-pong */
        dst[k] = s->pcm[i] ^ 0x80;                  /* senza segno -> con segno */
    }
}

/* Il buffer del mixer e' circolare: un blocco che scavalca la fine puo' essere
 * lungo al massimo quanto il suo margine (128). Si passa a pezzi, come fa
 * libdragon per i suoi WAV64. */
#define PEZZO 64
static void wave_read(void *ctx, samplebuffer_t *sbuf, int wpos, int wlen, bool seeking){
    while(wlen > 0){
        int n = wlen > PEZZO ? PEZZO : wlen;
        wave_fill(ctx, samplebuffer_append(sbuf, n), wpos, n);
        wpos += n; wlen -= n;
    }
}

/* lettura dalla ROM di un pezzo di MUSICS.BPA */
void dr_rom_read(uint32_t off, void *dst, int n){
    static uint32_t base;
    static uint8_t tmp[1040] __attribute__((aligned(16)));
    uint8_t *out = dst;
    if(!base) base = dfs_rom_addr("MUSICS.BPA");
    while(n > 0){
        int c = n > 1024 ? 1024 : n, skew = (base + off) & 1;
        data_cache_hit_writeback_invalidate(tmp, sizeof(tmp));
        dma_read(tmp, base + off - skew, (c + skew + 1) & ~1);
        memcpy(out, tmp + skew, c);
        out += c; off += c; n -= c;
    }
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

/* Chiamata dopo il caricamento: una forma d'onda per campione. I campioni del
 * gioco sono a 8 bit senza segno; il ping-pong viene srotolato in un anello. */
void dr_audio_load(void){
    if(!open_) return;
    dr_audio_unload();
    nsfx = SampleLib.n_samples;
    sfx = calloc(nsfx, sizeof(*sfx));
    for(int i=0;i<nsfx;i++){
        sampledata_t *d = &SampleLib.samples[i];
        int mode = d->flags & 3;
        int len = d->end_p - d->start_p + (mode ? 0 : 1);
        int loop = mode ? d->loopend_p - d->loopstart_p : 0;
        if(len <= 0 || loop < 0 || loop > len){ len = 1; loop = 0; mode = 0; }
        int mus = i < dr_mus_count() ? i : -1;
        if(mus >= 0){                       /* strumento della musica */
            dr_mus_info(mus, &len, &loop);
            mode = loop ? 1 : 0;
        }
        int extra = mode >= 2 ? loop : 0;
        sfx_t *s = &sfx[i];
        s->pcm = d->start_p;
        s->len = len;
        s->mus = mus;
        if(mus >= 0 && len <= 0){ s->mus = -1; s->len = len = 1; }   /* strumento vuoto */
        else if(mus >= 0 && len <= CORTO){
            s->ram = malloc(len);
            dr_mus_fetch(mus, 0, s->ram, len);
        }
        snprintf(s->name, sizeof(s->name), "sfx%d", i);
        s->wave.name = s->name;
        s->wave.bits = 8;
        s->wave.channels = 1;
        s->wave.frequency = OUT_HZ;
        s->wave.len = len + extra;
        s->wave.loop_len = loop ? loop + extra : 0;
        s->wave.read = wave_read;
        s->wave.ctx = s;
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

/* Da chiamare spesso: applica i comandi del gioco e produce audio. */
void dr_audio_update(void){
    if(!open_) return;
    apply();
    feed();
}
