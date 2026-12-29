/* Aggiunge il "64" al logo dei menu (menubg5, 640x480), a partire dall'immagine
 * originale dell'utente: si stringe "DEATH RALLY", tra la Y e il 64 si stendono
 * le "fiamme" prese tra la H e la R, poi le cifre in giallo-rosso. Si lavora una
 * riga alla volta, per non chiedere memoria al menu. */
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "logo.h"
void old_bpa_read(const char *, void *, const char *);
/* comporre il logo dura a lungo: la musica va rifornita durante il calcolo */
void dr_audio_update(void);
#include "logo64.h"

enum { W = 640, RIGA0 = 8, RIGA1 = 67,          /* righe toccate */
       Y0 = 12, ALTE = 47,                      /* righe delle lettere */
       SX0 = 28, SX1 = 628, LARGO = 538, IN = 16, CX = 552, CW = 84 };
typedef struct { uint8_t r, g, b; } rgb_t;

static float lanczos(float x){
    if(x == 0) return 1;
    if(x <= -3 || x >= 3) return 0;
    float p = 3.14159265f*x;
    return 3*sinf(p)*sinf(p/3)/(p*p);
}
static uint8_t otto(float v){ return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)(v + .5f); }
static rgb_t misto(rgb_t a, rgb_t b, int al){
    rgb_t c = { (a.r*(255-al)+b.r*al+127)/255, (a.g*(255-al)+b.g*al+127)/255, (a.b*(255-al)+b.b*al+127)/255 };
    return c;
}
/* stiramento lineare di una striscia di n pixel in m */
static rgb_t tira(const rgb_t *s, int n, int m, int i){
    float k = (float)n/m, c = (i+.5f)*k, f = k > 1 ? k : 1;
    int a = (int)floorf(c - f), b = (int)ceilf(c + f);
    float r = 0, g = 0, bl = 0, tot = 0;
    for(int j=a<0?0:a; j<b && j<n; j++){
        float w = 1 - fabsf((j+.5f-c)/f);
        if(w <= 0) continue;
        r += w*s[j].r; g += w*s[j].g; bl += w*s[j].b; tot += w;
    }
    rgb_t o = { otto(r/tot), otto(g/tot), otto(bl/tot) };
    return o;
}

int dr_logo_ok;
uint8_t dr_logo_firma[LOGO_H][LOGO_W];
uint8_t dr_logo_col[LOGO_N][3];

/* 24 passi dal giallo al rosso, piu' le tinte di bordo e sfumatura */
static void colori_logo(void){
    static const uint8_t altri[8][3] = { {72,12,0}, {110,25,0}, {150,45,0}, {190,80,0},
                                         {40,6,0}, {225,130,10}, {255,170,50}, {180,40,0} };
    for(int i=0;i<24;i++){
        float t = i/23.0f;
        dr_logo_col[i][0] = (uint8_t)(255-50*t);
        dr_logo_col[i][1] = (uint8_t)(200*powf(1-t,1.4f)+22);
        dr_logo_col[i][2] = (uint8_t)(40*(1-t));
    }
    memcpy(dr_logo_col+24, altri, sizeof(altri));
}

/* menu != 0: banner di menubg5; altrimenti la schermata del titolo, che ha una
 * palette sua e che il gioco non riscrive (si possono usare tutti i colori). */
static void componi(uint8_t *img, const uint8_t *pal, int menu){
    rgb_t colore[256];
    for(int i=0;i<256;i++){
        colore[i].r = (pal[3*i] > 63 ? 63 : pal[3*i])*255/63;
        colore[i].g = (pal[3*i+1] > 63 ? 63 : pal[3*i+1])*255/63;
        colore[i].b = (pal[3*i+2] > 63 ? 63 : pal[3*i+2])*255/63;
    }
    enum { TAP = 8 };
    float (*peso)[TAP] = malloc(LARGO*sizeof(*peso));
    if(!peso) return;                       /* senza memoria resta il logo originale */
    if(menu) colori_logo();
    const float scala = (float)(SX1-SX0)/LARGO;
    for(int x=0;x<LARGO;x++){
        float c = (x+.5f)*scala, tot = 0;
        int a = (int)floorf(c - 3*scala);
        for(int t=0;t<TAP;t++){ peso[x][t] = lanczos((a+t+.5f-c)/scala); tot += peso[x][t]; }
        for(int t=0;t<TAP;t++) peso[x][t] /= tot;
    }
    static uint8_t riga24[W];
    static uint32_t chiave[512];
    static uint8_t scelto[512];
    memset(chiave, 0, sizeof(chiave));
    memcpy(riga24, img + W*24, W);
    static rgb_t orig[W], out[W], src[64];

    static uint8_t usato[256];              /* colori gia' presenti nel banner */
    memset(usato, 0, sizeof(usato));
    for(int i=W*RIGA0;i<W*RIGA1;i++) usato[img[i]] = 1;
    for(int y=RIGA0;y<RIGA1;y++){
        dr_audio_update();
        for(int x=0;x<W;x++) orig[x] = out[x] = colore[img[W*y+x]];

        /* "DEATH RALLY" piu' stretto */
        for(int x=0;x<LARGO;x++){
            int a = (int)floorf((x+.5f)*scala - 3*scala);
            float r = 0, g = 0, b = 0;
            for(int t=0;t<TAP;t++){
                int j = a+t; j = j < 0 ? 0 : j >= SX1-SX0 ? SX1-SX0-1 : j;
                rgb_t p = orig[SX0+j];
                r += peso[x][t]*p.r; g += peso[x][t]*p.g; b += peso[x][t]*p.b;
            }
            rgb_t p = { otto(r), otto(g), otto(b) };
            out[IN+x] = misto(orig[IN+x], p, x < 20 ? 255*x/20 : 255);
        }
        for(int x=IN+LARGO;x<W;x++) out[x] = tira(orig+SX1, W-SX1, W-IN-LARGO, x-IN-LARGO);

        /* fiamme */
        int r = y - Y0;
        if(r >= 0 && r < ALTE){
            int da, a, n;
            if(y < 22){                     /* in cima: riga 24 scurita */
                da = logo64_da[24-Y0]+2; a = logo64_a[24-Y0]-2;
                float k = .35f + .65f*r/10;
                for(n=0; da+n<a && n<64; n++){
                    rgb_t p = colore[riga24[da+n]];
                    src[n].r = p.r*k; src[n].g = p.g*k; src[n].b = p.b*k;
                }
            }
            else {
                da = logo64_da[r]+2; a = logo64_a[r]-2;
                for(n=0; da+n<a && n<64; n++) src[n] = orig[da+n];
            }
            int primo = 20;
            for(int i=0;i<CW;i++) if(logo64_cifre[CW*r+i] > 128){ primo = i; break; }
            int ex = logo64_destra[r]+1, lf = CX + primo;
            if(n > 0){
                if(lf > ex) for(int i=0;i<lf-ex+2 && ex+i<W;i++) out[ex+i] = tira(src, n, lf-ex+2, i);
                int m = CX+CW-lf;
                for(int i=0;i<m && lf+i<W;i++){
                    float t = (float)i/(m > 1 ? m-1 : 1);
                    out[lf+i] = misto(out[lf+i], tira(src, n, m, i), t < .75f ? 255 : (int)(255*(1-t)/.25f));
                }
            }
        }

        /* bordo scuro delle cifre (dilatazione 3x3) e cifre */
        static uint8_t cifre[CW+6];          /* pixel coperti dal 64 */
        memset(cifre, 0, sizeof(cifre));
        for(int i=-3;i<CW+3 && CX+i<W;i++){
            int al = 0;
            for(int dy=-1;dy<=1;dy++) for(int dx=-1;dx<=1;dx++){
                int my = y-Y0+dy, mx = i+dx;
                if(my >= 0 && my < ALTE && mx >= 0 && mx < CW && logo64_cifre[CW*my+mx] > al) al = logo64_cifre[CW*my+mx];
            }
            if(al) cifre[i+3] = 1;
            if(al){ rgb_t scuro = { 72, 12, 0 }; out[CX+i] = misto(out[CX+i], scuro, al); }
        }
        if(r >= 0 && r < ALTE){
            float t = (float)r/(ALTE-1);
            rgb_t c = { (uint8_t)(255-50*t), (uint8_t)(200*powf(1-t,1.4f)+22), (uint8_t)(40*(1-t)) };
            for(int i=0;i<CW && CX+i<W;i++) out[CX+i] = misto(out[CX+i], c, logo64_cifre[CW*r+i]);
        }

        /* al colore piu' vicino. Scritta e fiamme usano solo i colori del banner
         * (rampa 0x60-0x7F e i pochi neri gia' presenti); il 64 anche i suoi */
        for(int x=0;x<W;x++){
            if(!(x & 63)) dr_audio_update();
            if(!memcmp(&out[x], &orig[x], sizeof(rgb_t))) continue;
            int cifra = x >= CX-3 && x < CX+CW+3 && cifre[x-CX+3];
            uint32_t k = 0x1000000u | ((uint32_t)cifra<<25) | (out[x].r<<16) | (out[x].g<<8) | out[x].b;
            unsigned h = (k ^ (k>>9) ^ (k>>17)) & 511;
            if(chiave[h] != k){
                int meglio = 0, dist = 1<<30;
                for(int i=0;i<256;i++){
                    int mio = menu && i >= LOGO_BASE && i < LOGO_BASE+LOGO_N;
                    if(menu && (mio ? !cifra : !(i >= 0x60 && i < 0x80) && !usato[i])) continue;
                    rgb_t q = colore[i];
                    if(mio){ const uint8_t *m = dr_logo_col[i-LOGO_BASE]; q.r = m[0]; q.g = m[1]; q.b = m[2]; }
                    int dr = q.r-out[x].r, dg = q.g-out[x].g, db = q.b-out[x].b;
                    int d = dr*dr+dg*dg+db*db;
                    if(d < dist){ dist = d; meglio = i; }
                }
                chiave[h] = k; scelto[h] = meglio;
            }
            img[W*y+x] = scelto[h];
        }
    }
    free(peso);
    if(!menu) return;
    for(int y=0;y<LOGO_H;y++) memcpy(dr_logo_firma[y], img + W*(LOGO_Y+y) + LOGO_X, LOGO_W);
    dr_logo_ok = 1;
}

void dr_patch_logo(uint8_t *img, const uint8_t *pal){ componi(img, pal, 1); }

/* Nel titolo lo stesso banner sta una riga piu' in alto. */
void dr_patch_titolo(uint8_t *img){
    static uint8_t pal[0x300];
    old_bpa_read("MENU.BPA", pal, "startscr.pal");
    componi(img - W, pal, 0);
}
