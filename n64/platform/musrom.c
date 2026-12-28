/* Musica S3M: in RAM restano solo intestazione, strumenti e pattern; i campioni
 * si leggono dalla cartuccia mentre suonano. La cifratura dei file .CMF si
 * toglie byte per byte in qualsiasi punto. Niente libdragon qui: la parte che
 * legge la ROM e' dr_rom_read() (audio.c), cosi' si puo' provare sul PC. */
#include <stdint.h>
#include <string.h>
#include <stddef.h>

void dr_rom_read(uint32_t off, void *dst, int n);   /* off = posizione in MUSICS.BPA */
void *dRMemory_alloc(size_t);

static uint32_t entry_off, entry_size;
static struct { uint32_t data; int len, loop; } smp[128];
static int nsmp;

static void fetch(uint32_t j, uint8_t *dst, int n){
    dr_rom_read(entry_off + j, dst, n);
    unsigned r = j % 7, add = 0xef*j + 0x93;
    for(int k=0; k<n; k++){
        unsigned v = dst[k];
        v = (v << r) | (v >> (8-r));
        dst[k] = (uint8_t)(v + add);
        add += 0xef;
        if(++r == 7) r = 0;
    }
}
static unsigned le16(uint32_t j){ uint8_t b[2]; fetch(j, b, 2); return b[0] | (b[1] << 8); }

/* Carica la parte che serve in RAM; *size diventa la sua lunghezza. */
void *dr_s3m_load(uint32_t off, uint32_t total, int *size){
    entry_off = off; entry_size = total; nsmp = 0;
    unsigned orders = le16(0x20), ins = le16(0x22), pats = le16(0x24);
    uint32_t end = 0x60 + orders + 2*ins + 2*pats + 32;
    for(unsigned i=0; i<ins; i++){
        uint32_t e = 16u*le16(0x60 + orders + 2*i) + 0x50;
        if(e > end) end = e;
    }
    for(unsigned i=0; i<pats; i++){
        uint32_t p = 16u*le16(0x60 + orders + 2*ins + 2*i);
        if(!p) continue;
        uint32_t e = p + le16(p) + 2;
        if(e > end) end = e;
    }
    if(end > total) end = total;
    uint8_t *buf = dRMemory_alloc(end);
    if(buf) fetch(0, buf, end);
    *size = end;
    return buf;
}

void dr_mus_clear(void){ nsmp = 0; }

/* Registra lo strumento successivo (stesso ordine della libreria dei campioni) */
void dr_mus_add(uint32_t data, uint32_t length, uint32_t loopstart, uint32_t loopend, int looped){
    if(nsmp >= 128) return;
    int len = length, loop = 0;
    if(data >= entry_size) len = 0;
    else if(len > (int)(entry_size - data)) len = entry_size - data;
    if(looped){
        int e = loopend < (uint32_t)len ? (int)loopend : len;
        if(e > (int)loopstart){ loop = e - loopstart; len = e; }
    }
    smp[nsmp].data = data; smp[nsmp].len = len; smp[nsmp].loop = loop; nsmp++;
}

int dr_mus_count(void){ return nsmp; }
void dr_mus_info(int i, int *len, int *loop){ *len = smp[i].len; *loop = smp[i].loop; }
/* n campioni a partire da pos, gia' con segno */
void dr_mus_fetch(int i, int pos, int8_t *dst, int n){
    /* dst sta in memoria senza cache: si decodifica a parte e si copia */
    static uint8_t tmp[512] __attribute__((aligned(16)));
    uint32_t at = smp[i].data + pos;
    while(n > 0){
        int c = n > (int)sizeof(tmp) ? (int)sizeof(tmp) : n;
        fetch(at, tmp, c);
        for(int k=0; k<c; k++) tmp[k] ^= 0x80;
        memcpy(dst, tmp, c);
        dst += c; at += c; n -= c;
    }
}
