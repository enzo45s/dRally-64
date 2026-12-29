/* Scritte disegnate nella grafica dei menu che citano tasti del PC.
 * Si correggono appena decodificate, riusando lettere e colori originali:
 * gli asset non vengono toccati. Le immagini sono larghe 640 e a sfondo pieno
 * (nessun indice trasparente), le posizioni sono quelle degli asset 1.1. */
#include <stdint.h>
#include <string.h>

#define W 640
#define PX(p,x,y) ((p)[W*(y)+(x)])

/* "F2 - QUICK SAVE" / "F3 - QUICK LOAD" -> "C LEFT - QUICK SAVE" /
 * "C RIGHT - QUICK LOAD", allineate a destra, dentro le colonne che la VI mostra. Le lettere sono quelle delle due
 * righe originali (righe di 8 pixel); T, R, G e H, che non ci sono, hanno la
 * sola maschera e prendono il colore della I riga per riga. */
static const struct { char c; uint8_t w; uint16_t x; uint8_t y, riga[8]; } voci[] = {
    {'F', 7, 522, 0, {0x00,0x7f,0x07,0x1f,0x1f,0x03,0x07,0x00}},
    {'-', 3, 544, 0, {0x00,0x00,0x00,0x07,0x07,0x00,0x00,0x00}},
    {'Q', 8, 554, 0, {0x1c,0x7f,0x67,0xe3,0xfb,0x7f,0x7e,0x60}},
    {'U', 7, 564, 0, {0x00,0x63,0x63,0x63,0x63,0x7f,0x3e,0x00}},
    {'I', 2, 574, 0, {0x00,0x03,0x03,0x03,0x03,0x03,0x03,0x00}},
    {'C', 8, 578, 0, {0x38,0xfe,0x46,0x07,0x07,0xfe,0xfc,0x00}},
    {'K', 7, 588, 0, {0x00,0x73,0x3f,0x1f,0x3f,0x73,0x77,0x00}},
    {'S', 7, 602, 0, {0x1c,0x7f,0x37,0x7f,0x71,0x7f,0x3f,0x00}},
    {'A', 7, 611, 0, {0x00,0x1e,0x3e,0x36,0x3f,0x7f,0x63,0x00}},
    {'V', 8, 619, 0, {0x00,0xe7,0x66,0x7e,0x3c,0x3c,0x3c,0x00}},
    {'E', 6, 629, 0, {0x20,0x3f,0x33,0x1f,0x1f,0x3f,0x3f,0x00}},
    {'L', 7, 602, 8, {0x00,0x07,0x07,0x07,0x07,0x7f,0x7f,0x00}},
    {'O', 8, 610, 8, {0x38,0xfe,0xe6,0xc7,0xc7,0xfe,0x7c,0x00}},
    {'D', 7, 630, 8, {0x00,0x3f,0x7b,0x73,0x73,0x7f,0x3f,0x00}},
    {'T', 6, 0, 0, {0x00,0x3f,0x3f,0x0c,0x0c,0x0c,0x0c,0x00}},
    {'R', 6, 0, 0, {0x00,0x1f,0x33,0x33,0x1f,0x1b,0x33,0x00}},
    {'H', 6, 0, 0, {0x00,0x33,0x33,0x3f,0x3f,0x33,0x33,0x00}},
    {'G', 6, 0, 0, {0x00,0x3e,0x03,0x3b,0x33,0x33,0x3e,0x00}},
};
static int voce(char c){
    int i = 0;
    while(voci[i].c != c) i++;
    return i;
}
void dr_patch_quicksave(uint8_t *img){
    static const char *const testo[2] = { "C LEFT - QUICK SAVE", "C RIGHT - QUICK LOAD" };
    enum { SPAZIO = 4, DESTRA = 632, IX = 574 };
    static uint8_t old[W*16];
    memcpy(old, img, sizeof(old));
    int largo = 0;
    for(int r=0;r<2;r++){
        int w = -1;
        for(const char *s=testo[r];*s;s++) w += *s == ' ' ? SPAZIO : voci[voce(*s)].w + 1;
        if(w > largo) largo = w;
    }
    int x0 = DESTRA - largo, da = x0 - 2;
    /* sfondo: si ripetono le tre colonne subito a sinistra */
    for(int y=0;y<16;y++) for(int x=da;x<W;x++) PX(img,x,y) = PX(old, da-1-((x-da)%3), y);
    for(int r=0;r<2;r++){
        int x = x0;
        for(const char *s=testo[r];*s;s++){
            if(*s == ' '){ x += SPAZIO; continue; }
            int v = voce(*s);
            for(int y=0;y<8;y++){
                uint8_t ink = PX(old, IX, y);
                for(int i=0;i<voci[v].w;i++)
                    if(voci[v].riga[y] & (1u << i))
                        PX(img, x+i, 8*r+y) = voci[v].x ? PX(old, voci[v].x+i, voci[v].y+y) : ink;
            }
            x += voci[v].w + 1;
        }
    }
}

/* "PRESS ENTER TO SIGN UP" -> "PRESS A TO SIGN UP". La A e' quella di
 * "UNDERGROUND MARKET" (blacktx1), stesso carattere. */
void dr_patch_signup(uint8_t *img, const uint8_t *market){
    static const struct { int x0, x1; } word[5] =
        {{36,138},{0,0},{284,322},{341,416},{438,476}};   /* 1 = la A */
    enum { AX0 = 391, AX1 = 407, GAP = 20, H = 16 };
    static uint8_t old[W*H];
    memcpy(old, img, sizeof(old));
    for(int y=0;y<H;y++)                     /* sfondo preso tra due parole */
        for(int x=36;x<477;x++) PX(img,x,y) = PX(old, 141 + x%14, y);
    int total = AX1 - AX0 + 4*GAP;
    for(int i=0;i<5;i++) if(i != 1) total += word[i].x1 - word[i].x0;
    int x = 256 - total/2;                   /* stesso centro dell'originale */
    for(int i=0;i<5;i++){
        const uint8_t *src = i == 1 ? market : old;
        int a = i == 1 ? AX0 : word[i].x0, b = i == 1 ? AX1 : word[i].x1;
        for(int y=0;y<H;y++) memcpy(&PX(img,x,y), &PX(src,a,y), b-a);
        x += b - a + GAP;
    }
}

/* Patente: "cursor keys" -> "D-Pad" e una terza riga per i tasti C. Le lettere
 * sono ritagliate dalle due righe originali; G, I, /, - e virgola, che li' non
 * ci sono, si ricavano da C e L o si disegnano. Riquadro 530x249. */
#define LW 530
#define LP(p,x,y) ((p)[LW*(y)+(x)])
enum { SFONDO = 96, GH = 11, BASE = 8 };   /* righe base-8..base+2 */
static const struct { char c; uint16_t x; uint8_t w, base; } lettere[] = {
    {'A',467,8,48},
    {'C',456,9,48},
    {'D',228,8,48},
    {'E',307,7,48},
    {'F',393,7,48},
    {'H',295,8,48},
    {'J',238,6,48},
    {'K',199,8,33},
    {'L',344,7,48},
    {'N',163,8,48},
    {'O',417,9,48},
    {'P',86,7,48},
    {'R',478,7,48},
    {'S',259,7,48},
    {'T',284,8,48},
    {'U',429,8,48},
    {'W',53,12,48},
    {'Y',408,8,48},
};
typedef struct { uint8_t w, px[GH][16]; } glifo_t;

static void glifo(const uint8_t *img, char c, glifo_t *g){
    memset(g, 0, sizeof(*g));
    char da = c == 'G' ? 'C' : c == 'I' ? 'L' : (c == '/' || c == ',' || c == '-') ? 'O' : c;
    unsigned i = 0;
    while(i < sizeof(lettere)/sizeof(*lettere) && lettere[i].c != da) i++;
    if(i == sizeof(lettere)/sizeof(*lettere)) return;
    int x0 = lettere[i].x, w = lettere[i].w, top = lettere[i].base - BASE;
    g->w = w;
    for(int y=0;y<GH;y++)
        for(int x=0;x<w;x++){ uint8_t p = LP(img,x0+x,top+y); g->px[y][x] = p == SFONDO ? 0 : p; }
    /* inchiostro: il pixel a meta' del tratto sinistro */
    uint8_t ink = 0;
    for(int x=0;x<w && !ink;x++) ink = g->px[BASE-3][x];
    if(c == 'I'){ g->w = 3; }
    else if(c == 'G'){
        for(int x=w-4;x<w;x++) g->px[BASE-3][x] = ink;
        for(int y=BASE-3;y<BASE;y++){ g->px[y][w-2] = ink; g->px[y][w-1] = ink; }
    }
    else if(da != c){
        memset(g->px, 0, sizeof(g->px));
        if(c == '-'){ g->w = 5; for(int x=0;x<5;x++) g->px[BASE-4][x] = g->px[BASE-3][x] = ink; }
        if(c == ','){ g->w = 3; g->px[BASE-1][1] = g->px[BASE-1][2] = g->px[BASE][1] = g->px[BASE][2] = ink; g->px[BASE+1][1] = ink; g->px[BASE+2][0] = ink; }
        if(c == '/'){ g->w = 7; for(int y=0;y<7;y++){ int x = 5 - y*5/6; g->px[BASE-7+y][x] = g->px[BASE-7+y][x+1] = ink; } }
    }
}

void dr_patch_licence(uint8_t *img){
    static const char *const riga[3] = {
        "USE THE D-PAD TO SELECT A FACE FOR YOUR",
        "OWN PLAYER AND TO ADJUST THE COLOR OF YOUR CAR",
        "C UP/DOWN PICKS A LETTER, C RIGHT ADDS, C LEFT DELETES",
    };
    static const int base[3] = {29, 41, 53};
    enum { SPAZIO = 7, TRA = 2, CENTRO = 265 };
    static uint8_t out[3][GH][LW];
    memset(out, 0, sizeof(out));
    for(int r=0;r<3;r++){                  /* prima si compone, poi si cancella */
        int w = -TRA; glifo_t g;
        for(const char *s=riga[r];*s;s++){
            if(*s == ' '){ w += SPAZIO; continue; }
            glifo(img,*s,&g); w += g.w + TRA;
        }
        int x = CENTRO - w/2;
        for(const char *s=riga[r];*s;s++){
            if(*s == ' '){ x += SPAZIO; continue; }
            glifo(img,*s,&g);
            for(int y=0;y<GH;y++) for(int i=0;i<g.w;i++) if(g.px[y][i] && x+i >= 0 && x+i < LW) out[r][y][x+i] = g.px[y][i];
            x += g.w + TRA;
        }
    }
    for(int y=21;y<59;y++) for(int x=20;x<511;x++) LP(img,x,y) = SFONDO;
    for(int r=0;r<3;r++) for(int y=0;y<GH;y++) for(int x=0;x<LW;x++)
        if(out[r][y][x]) LP(img,x,base[r]-BASE+y) = out[r][y][x];
}

/* "PRESS / ESC TO / CHICKEN OUT" (sfida finale, escbox 115x104) -> "B TO".
 * La B in quel carattere non c'e': ha l'asta e le pance delle altre maiuscole.
 * "TO" e' quella originale; lo sfondo si riprende da righe vuote con lo stesso
 * passo del puntinato (8). Indici >= 6: lettera; sotto: sfondo. */
void dr_patch_chicken(uint8_t *img){
    enum { BW = 115, TO_X = 68, TO_W = 23, BX = 37, GAP = 8, Y = 34, H = 11 };
    static const uint8_t B[H][11] = {
        {10,13,13,13,13,13,13,13,12, 8, 0},
        { 8,15,15,15,15,15,15,15,15,15,11},
        { 8,15,15,15,13,13,13,14,15,15,15},
        { 8,15,15,15, 0, 0, 0, 0,15,15,15},
        { 8,15,15,15,13,13,13,15,15,15,11},
        { 8,15,15,15,15,15,15,15,15,11, 0},
        { 8,15,15,15,13,13,13,14,15,15,13},
        { 8,15,15,15, 0, 0, 0, 0,15,15,15},
        { 8,15,15,15,13,13,13,14,15,15,15},
        { 8,15,15,15,15,15,15,15,15,15,11},
        {10,13,13,13,13,13,13,13,12, 8, 0},
    };
    static uint8_t old[BW*(H+2)];
    memcpy(old, img + BW*(Y-1), sizeof(old));
    for(int y=Y-1;y<=Y+H;y++) memcpy(img + BW*y + 8, img + BW*(24 + (y-24)%8) + 8, 100);
    for(int y=0;y<H;y++)
        for(int x=0;x<11;x++) if(B[y][x]) img[BW*(Y+y) + BX + x] = B[y][x];
    for(int y=0;y<H+2;y++)
        for(int x=0;x<TO_W;x++){
            uint8_t v = old[BW*y + TO_X + x];
            if(v >= 6) img[BW*(Y-1+y) + BX + 11 + GAP + x] = v;
        }
}
