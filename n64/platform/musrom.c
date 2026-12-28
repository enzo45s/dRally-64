/* Campioni di musica ed effetti letti dalla cartuccia mentre suonano: in RAM
 * restano solo lo spartito S3M e pochi indici. La cifratura dei file .CMF si
 * toglie byte per byte in qualsiasi punto; gli effetti (XM) sono salvati come
 * differenze, quindi ogni 64 campioni si ricorda il valore accumulato.
 * Niente libdragon qui: la ROM si legge con dr_rom_get() (audio.c), cosi' si
 * puo' provare tutto sul PC. */
#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

/* n byte (al massimo 1024) da off di MUSICS.BPA; validi fino alla chiamata dopo */
const uint8_t *dr_rom_get(uint32_t off, int n);
void *dRMemory_alloc(size_t);

#define PASSO 64
enum { PCM8, DELTA8, DELTA16 };
typedef struct {
    uint32_t base, data;        /* inizio del file nel BPA, dei dati nel file */
    int len, loop, mode, tipo;  /* mode: 0 no, 1 avanti, 2 ping-pong */
    uint16_t *cp;               /* valore accumulato prima del campione k*PASSO */
    int volume, finetune, rel;
} smp_t;
#define MAXS 160
static smp_t smp[MAXS];
static int nsmp;
#define NCP 16384               /* 1 M di campioni XM */
static uint16_t cps[NCP];
static int ncp;

/* n byte decifrati dalla posizione j del file che inizia in base */
static void fetch(uint32_t base, uint32_t j, uint8_t *dst, int n){
    unsigned r = j % 7, add = 0xef*j + 0x93;
    while(n > 0){
        int c = n > 1024 ? 1024 : n;
        const uint8_t *s = dr_rom_get(base + j, c);
        for(int k=0; k<c; k++){
            unsigned v = s[k];
            v = (v << r) | (v >> (8-r));
            dst[k] = (uint8_t)(v + add);
            add += 0xef;
            if(++r == 7) r = 0;
        }
        dst += c; j += c; n -= c;
    }
}
static uint32_t le(uint32_t base, uint32_t j, int bytes){
    uint8_t b[4] = {0,0,0,0};
    fetch(base, j, b, bytes);
    return b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24);
}

void dr_mus_clear(void){
    ncp = 0;
    memset(smp, 0, sizeof(smp));
    nsmp = 0;
}
int dr_mus_count(void){ return nsmp; }
void dr_mus_info(int i, int *len, int *loop, int *mode){
    *len = smp[i].len; *loop = smp[i].loop; *mode = smp[i].mode;
}

/* n campioni (con segno, 8 bit) a partire da pos, con pos+n <= len */
void dr_mus_fetch(int i, int pos, int8_t *dst, int n){
    static uint8_t tmp[1024];
    smp_t *s = &smp[i];
    while(n > 0){
        int c = n > 256 ? 256 : n;
        if(s->tipo == PCM8){
            fetch(s->base, s->data + pos, tmp, c);
            for(int k=0;k<c;k++) dst[k] = tmp[k] ^ 0x80;
        } else {
            int primo = pos - pos % PASSO, tot = pos + c - primo;
            int bps = s->tipo == DELTA16 ? 2 : 1;
            unsigned v = s->cp[primo / PASSO];
            fetch(s->base, s->data + (uint32_t)primo*bps, tmp, tot*bps);
            for(int k=0;k<tot;k++){
                if(bps == 2) v += tmp[2*k] | (tmp[2*k+1] << 8);
                else v += tmp[k];
                if(primo + k >= pos) dst[primo + k - pos] = (int8_t)(bps == 2 ? v >> 8 : v);
            }
        }
        pos += c; dst += c; n -= c;
    }
}

/* ---- spartito S3M: intestazione, strumenti e pattern ---- */
static uint32_t s3m_base, s3m_size;

void *dr_s3m_load(uint32_t off, uint32_t total, int *size){
    s3m_base = off; s3m_size = total;
    unsigned orders = le(off, 0x20, 2), ins = le(off, 0x22, 2), pats = le(off, 0x24, 2);
    uint32_t end = 0x60 + orders + 2*ins + 2*pats + 32;
    for(unsigned i=0; i<ins; i++){
        uint32_t e = 16u*le(off, 0x60 + orders + 2*i, 2) + 0x50;
        if(e > end) end = e;
    }
    for(unsigned i=0; i<pats; i++){
        uint32_t p = 16u*le(off, 0x60 + orders + 2*ins + 2*i, 2);
        if(!p) continue;
        uint32_t e = p + le(off, p, 2) + 2;
        if(e > end) end = e;
    }
    if(end > total) end = total;
    uint8_t *buf = dRMemory_alloc(end);
    if(buf) fetch(off, 0, buf, end);
    *size = end;
    return buf;
}

/* strumento S3M successivo (stesso ordine della libreria dei campioni) */
void dr_mus_add(uint32_t data, uint32_t length, uint32_t loopstart, uint32_t loopend, int looped){
    if(nsmp >= MAXS) return;
    smp_t *s = &smp[nsmp++];
    int len = length, loop = 0;
    if(data >= s3m_size) len = 0;
    else if(len > (int)(s3m_size - data)) len = s3m_size - data;
    if(looped){
        int e = loopend < (uint32_t)len ? (int)loopend : len;
        if(e > (int)loopstart){ loop = e - loopstart; len = e; }
    }
    s->base = s3m_base; s->data = data; s->tipo = PCM8;
    s->len = len; s->loop = loop; s->mode = loop ? 1 : 0;
}

/* ---- effetti XM: si scorre il file senza caricarlo ---- */
static void xm_sample(uint32_t base, uint32_t data, uint32_t hdr){
    smp_t *s = &smp[nsmp++];
    int size = le(base, hdr, 4), loop_start = le(base, hdr+4, 4), loop_len = le(base, hdr+8, 4);
    int type = le(base, hdr+14, 1);
    s->volume = le(base, hdr+12, 1);
    s->finetune = (int8_t)le(base, hdr+13, 1);
    s->rel = (int8_t)le(base, hdr+16, 1);

    /* stessi conti di sound2.c, in byte, poi la riduzione a 8 bit di sound4.c */
    int flags = ((type&0x10)>>2) | (type&3);
    int bps = (flags&4) ? 2 : 1;
    int end = size - bps, ls = loop_start - bps, le_ = loop_start + loop_len - bps;
    if(loop_len == 0) flags &= 0xfc;
    if((flags&3) && le_ < end) end = le_;
    else if(flags&3) le_ = end;
    if(bps == 2){ end /= 2; ls /= 2; le_ /= 2; }

    s->base = base; s->data = data; s->tipo = bps == 2 ? DELTA16 : DELTA8;
    s->mode = flags & 3;
    s->len = end + (s->mode ? 0 : 1);
    s->loop = s->mode ? le_ - ls : 0;
    if(s->len < 0) s->len = 0;

    /* giro unico sul campione per segnare i valori accumulati */
    int n = size / bps;
    if(ncp + n/PASSO + 2 > NCP){ s->len = 0; return; }
    s->cp = cps + ncp;
    ncp += n/PASSO + 2;
    static uint8_t tmp[PASSO*2];
    unsigned v = 0;
    for(int k=0; k<=n; k+=PASSO){
        s->cp[k/PASSO] = v;
        int c = n - k < PASSO ? n - k : PASSO;
        if(c <= 0) break;
        fetch(base, data + (uint32_t)k*bps, tmp, c*bps);
        for(int i=0;i<c;i++) v += bps == 2 ? tmp[2*i] | (tmp[2*i+1] << 8) : tmp[i];
    }
}

/* Registra il primo campione di ogni strumento. */
void dr_xm_load(uint32_t base){
    uint32_t p = 0x3c + le(base, 0x3c, 4);
    unsigned pats = le(base, 0x46, 2), ins = le(base, 0x48, 2);
    for(unsigned i=0;i<pats;i++) p += le(base, p, 4) + le(base, p+7, 2);
    for(unsigned i=0;i<ins && nsmp<MAXS;i++){
        uint32_t isize = le(base, p, 4);
        unsigned n = le(base, p+0x1b, 2);
        if(!n){
            smp_t *s = &smp[nsmp++];        /* strumento vuoto */
            s->len = 0;
            p += isize;
            continue;
        }
        uint32_t shs = le(base, p+0x1d, 4), hdr = p + isize, data = hdr + shs*n;
        xm_sample(base, data, hdr);
        for(unsigned k=0;k<n;k++) data += le(base, hdr + shs*k, 4);
        p = data;
    }
}

/* volume, finetune e nota relativa dello strumento XM i (contando dall'inizio
 * della libreria: prima la musica, poi gli effetti) */
int dr_xm_info(int i, int *volume, int *finetune, int *rel){
    if(i < 0 || i >= nsmp || !smp[i].cp) return 0;
    *volume = smp[i].volume; *finetune = smp[i].finetune; *rel = smp[i].rel;
    return 1;
}

/* copia dell'intestazione XM; ricorda dov'e' il file per dr_xm_load */
unsigned int dr_xm_base;
void *dr_xm_header(unsigned int off, unsigned int size){
    uint8_t *h = dRMemory_alloc(size);
    dr_xm_base = off;
    if(h) fetch(off, 0, h, size);
    return h;
}
