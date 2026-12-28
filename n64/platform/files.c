/* fopen del gioco: lettura da DragonFS, scrittura in RAM. Salvataggi (DR.SG0-7)
 * e configurazione (DR.CFG) vengono copiati anche nella SRAM della cartuccia. */
#include <libdragon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

FILE *__real_fopen(const char *name, const char *mode);
int __real_fclose(FILE *f);

#define NFILES 10      /* 8 salvataggi e DR.CFG */
#define CAP (4*1024)   /* salvataggi e DR.CFG stanno in 4 KB */
static char buffers[NFILES][CAP] __attribute__((aligned(8)));
static struct { char name[64]; char *data; size_t len; FILE *open; int writing; } ram[NFILES];

/* SRAM da 32 KB: 8 posti da 0x900 byte e, dopo, la configurazione (0x1000).
 * Ogni regione: intestazione di 16 byte + dati. */
#define MAGIC 0x44525356u   /* "DRSV" */
#define NSAVE 9
typedef struct { uint32_t magic, len, sum, pad; } head_t;
static uint8_t image[0x1000] __attribute__((aligned(16)));
static int sram_ok;

static void region(int k, size_t *off, size_t *size){
    *off = k < 8 ? k * 0x900 : 8 * 0x900;
    *size = k < 8 ? 0x900 : 0x1000;
}
static const char *save_name(int k){
    static char n[8];
    if(k == 8) return "DR.CFG";
    snprintf(n, sizeof(n), "DR.SG%d", k);
    return n;
}
static uint32_t checksum(const uint8_t *p, size_t n){
    uint32_t h = 2166136261u;
    while(n--) h = (h ^ *p++) * 16777619u;
    return h;
}
static int find(const char *name);

/* Dimensione dell'immagine (menu Configure), in percento. Sta in una zona a
 * parte, dopo la configurazione: salvataggi e DR.CFG non cambiano formato. */
#define ZOOM_OFF 0x5800
#define ZOOM_MAGIC 0x44525A4Du   /* "DRZM" */
int dr_zoom_percent = 100;

void dr_zoom_save(void){
    if(!sram_ok) return;
    head_t h = { ZOOM_MAGIC, dr_zoom_percent, 0, 0 };
    h.sum = checksum((uint8_t *)&h.len, sizeof(h.len));
    memcpy(image, &h, sizeof(h));
    sram_write(image, ZOOM_OFF, sizeof(h));
}
static void zoom_load(void){
    head_t h;
    sram_read(image, ZOOM_OFF, sizeof(h));
    memcpy(&h, image, sizeof(h));
    if(h.magic == ZOOM_MAGIC && h.sum == checksum((uint8_t *)&h.len, sizeof(h.len))
       && h.len >= 85 && h.len <= 100) dr_zoom_percent = h.len;
}

/* All'avvio: legge la SRAM. Ritorna il numero di file trovati, -1 se non c'e'. */
int dr_storage_init(void){
    sram_init();
    sram_ok = sram_detect() > 0;
    if(!sram_ok) return -1;
    zoom_load();
    int found = 0;
    for(int k=0; k<NSAVE; k++){
        size_t off, size; region(k, &off, &size);
        sram_read(image, off, size);
        head_t h; memcpy(&h, image, sizeof(h));
        if(h.magic != MAGIC || h.len == 0 || h.len > size - sizeof(h)) continue;
        if(checksum(image + sizeof(h), h.len) != h.sum) continue;
        for(int i=0;i<NFILES;i++) if(!ram[i].data){
            ram[i].data = buffers[i]; strcpy(ram[i].name, save_name(k));
            memcpy(ram[i].data, image + sizeof(h), h.len); ram[i].len = h.len;
            found++; break;
        }
    }
    return found;
}

static void store(int i){
    if(!sram_ok) return;
    for(int k=0; k<NSAVE; k++){
        if(strcmp(ram[i].name, save_name(k))) continue;
        size_t off, size; region(k, &off, &size);
        if(ram[i].len > size - sizeof(head_t)){ printf("SRAM: %s troppo grande\n", ram[i].name); return; }
        head_t h = { MAGIC, ram[i].len, checksum((uint8_t *)ram[i].data, ram[i].len), 0 };
        memset(image, 0, size);
        memcpy(image, &h, sizeof(h));
        memcpy(image + sizeof(h), ram[i].data, ram[i].len);
        sram_write(image, off, size);
        return;
    }
}

static int find(const char *name){
    for(int i=0;i<NFILES;i++) if(ram[i].data && !strcmp(ram[i].name, name)) return i;
    return -1;
}

FILE *__wrap_fopen(const char *name, const char *mode){
    if(strchr(name, ':')) return __real_fopen(name, mode);
    while(name[0]=='.' && (name[1]=='/' || name[1]=='\\')) name += 2;
    int i = find(name);
    if(mode[0]=='w'){
        for(int k=0; i<0 && k<NFILES; k++) if(!ram[k].data) i = k;
        if(i<0 || strlen(name) >= sizeof(ram[0].name)){ errno = ENOSPC; return NULL; }
        if(!ram[i].data){ ram[i].data = buffers[i]; strcpy(ram[i].name, name); }
        ram[i].len = 0; ram[i].writing = 1;
        return ram[i].open = fmemopen(ram[i].data, CAP, "w+");
    }
    if(i>=0){
        ram[i].writing = 0;
        return ram[i].open = fmemopen(ram[i].data, ram[i].len ? ram[i].len : 1, "r");
    }
    char path[96];
    snprintf(path, sizeof(path), "rom:/%s", name);
    for(char *p = path; *p; p++) if(*p=='\\') *p = '/';
    return __real_fopen(path, mode);
}

int __wrap_fclose(FILE *f){
    int i = 0;
    while(i<NFILES && ram[i].open != f) i++;
    if(i == NFILES) return __real_fclose(f);
    int writing = ram[i].writing;
    if(writing){ fseek(f, 0, SEEK_END); long n = ftell(f); ram[i].len = n>0 ? n : 0; }
    ram[i].open = NULL; ram[i].writing = 0;
    int r = __real_fclose(f);       /* prima chiude: i dati arrivano nel buffer */
    if(writing) store(i);
    return r;
}
