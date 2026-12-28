/* Scritte disegnate nella grafica che citano tasti del PC: si correggono al
 * volo, sugli stessi pixel a 8 bit, senza toccare gli asset. */
#include <stdint.h>
#include <string.h>

#define W 640

/* indice di colore piu' usato in un rettangolo (0 = trasparente, escluso) */
static uint8_t common(const uint8_t *src, int x0, int x1, int y0, int y1){
    int n[256] = {0}, best = 0;
    for(int y=y0;y<y1;y++) for(int x=x0;x<x1;x++) n[src[W*y+x]]++;
    for(int i=1;i<256;i++) if(n[i] > (best ? n[best] : 0)) best = i;
    return best;
}

/* --- negozio: intestazione 640x16, etichetta a destra ------------------- */
static const struct { char c; uint8_t r[7]; } font[] = {
    {'A',{14,17,17,31,17,17,17}}, {'C',{14,17,16,16,16,17,14}}, {'D',{30,17,17,17,17,17,30}},
    {'E',{31,16,16,30,16,16,31}}, {'F',{31,16,16,30,16,16,16}}, {'G',{14,17,16,23,17,17,14}},
    {'H',{17,17,17,31,17,17,17}}, {'I',{14,4,4,4,4,4,14}},      {'K',{17,18,20,24,20,18,17}},
    {'L',{16,16,16,16,16,16,31}}, {'O',{14,17,17,17,17,17,14}}, {'Q',{14,17,17,17,21,18,13}},
    {'R',{30,17,17,30,20,18,17}}, {'S',{15,16,16,14,1,1,30}},   {'T',{31,4,4,4,4,4,4}},
    {'U',{17,17,17,17,17,17,14}}, {'V',{17,17,17,17,17,10,4}},  {'-',{0,0,0,31,0,0,0}},
};
static void text(uint8_t *dst, int x, int y, const char *s, uint8_t col){
    for(; *s; s++, x+=6)
        for(unsigned g=0; g<sizeof(font)/sizeof(font[0]); g++){
            if(font[g].c != *s) continue;
            for(int r=0;r<7;r++) for(int c=0;c<5;c++)
                if(font[g].r[r] & (16>>c)) dst[W*(y+r)+x+c] = col;
        }
}
void dr_shop_header(uint8_t *screen, const uint8_t *src){
    uint8_t *dst = screen + W*92;
    for(int y=0;y<16;y++) for(int x=0;x<480;x++)
        if(src[W*y+x]) dst[W*y+x] = src[W*y+x];
    uint8_t col = common(src, 480, W, 0, 16);
    if(!col) col = common(src, 0, 480, 0, 16);
    text(dst, 512, 0, "C LEFT  - SAVE", col);
    text(dst, 512, 9, "C RIGHT - LOAD", col);
}

/* --- iscrizione: titolo 640x32, "PRESS ENTER TO SIGN UP" ---------------- */
void dr_signup_title(uint8_t *screen, const uint8_t *src){
    uint8_t *dst = screen + W*80;
    int top = 0, bot, used[W] = {0};
    /* prima fascia di righe non vuote: il titolo (sotto c'e' EASY/MEDIUM/HARD) */
    #define EMPTY_ROW(y) (!common(src, 0, W, y, (y)+1))
    while(top < 32 && EMPTY_ROW(top)) top++;
    for(bot = top; bot < 32 && !EMPTY_ROW(bot); bot++);
    for(int y=top;y<bot;y++) for(int x=0;x<W;x++) used[x] |= src[W*y+x];

    /* le 5 parole sono separate dai 4 spazi vuoti piu' larghi */
    int first = 0, last = W-1, gs[4] = {0}, gw[4] = {0};
    while(first < W && !used[first]) first++;
    while(last > first && !used[last]) last--;
    for(int x=first, start=-1; x<=last; x++){
        if(!used[x]){ if(start < 0) start = x; continue; }
        if(start < 0) continue;
        int w = x - start, k = 0;
        for(int i=1;i<4;i++) if(gw[i] < gw[k]) k = i;
        if(w > gw[k]){ gw[k] = w; gs[k] = start; }
        start = -1;
    }
    for(int i=0;i<4;i++) for(int j=i+1;j<4;j++) if(gs[j] < gs[i]){
        int t = gs[i]; gs[i] = gs[j]; gs[j] = t; t = gw[i]; gw[i] = gw[j]; gw[j] = t;
    }
    int ok = bot - top >= 8 && gw[0] && gw[1] && gw[2] && gw[3];

    for(int y=0;y<32;y++) for(int x=0;x<W;x++)     /* il resto com'e' */
        if(src[W*y+x] && !(ok && y >= top && y < bot)) dst[W*y+x] = src[W*y+x];
    if(!ok) return;

    int ws[5] = { first, gs[0]+gw[0], gs[1]+gw[1], gs[2]+gw[2], gs[3]+gw[3] };
    int we[5] = { gs[0], gs[1], gs[2], gs[3], last+1 };
    int h = bot - top, aw = (we[1]-ws[1]) / 5, th = h/6 + 1;
    int gap = (gw[0] + gw[1] + gw[2] + gw[3]) / 4;
    int total = aw + 4*gap;
    for(int i=0;i<5;i++) if(i != 1) total += we[i] - ws[i];
    int x = (first + last + 1 - total) / 2;

    for(int i=0;i<5;i++){
        if(i == 1){                                /* la lettera A */
            for(int y=0;y<h;y++){
                uint8_t col = common(src, ws[1], we[1], top+y, top+y+1);
                int in = (aw/3) * (h-1-y) / (h-1); /* lati inclinati */
                for(int c=0;c<aw;c++){
                    int side = (c >= in && c < in+th) || (c < aw-in && c >= aw-in-th);
                    int bar = (y < th || (y >= h/2 && y < h/2+th)) && c >= in && c < aw-in;
                    if(col && (side || bar)) dst[W*(top+y)+x+c] = col;
                }
            }
            x += aw + gap;
        } else {
            for(int y=top;y<bot;y++) for(int c=ws[i];c<we[i];c++)
                if(src[W*y+c]) dst[W*y+x+c-ws[i]] = src[W*y+c];
            x += we[i] - ws[i] + gap;
        }
    }
}
