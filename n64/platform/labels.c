/* Scritte disegnate nella grafica dei menu che citano tasti del PC.
 * Si correggono appena decodificate, riusando lettere e colori originali:
 * gli asset non vengono toccati. Le immagini sono larghe 640 e a sfondo pieno
 * (nessun indice trasparente), le posizioni sono quelle degli asset 1.1. */
#include <stdint.h>
#include <string.h>

#define W 640
#define PX(p,x,y) ((p)[W*(y)+(x)])

/* "F2 - QUICK SAVE" / "F3 - QUICK LOAD": al posto di F2/F3 la C (presa da
 * QUICK) e una freccia, cioe' i tasti C sinistra e C destra. */
void dr_patch_quicksave(uint8_t *img){
    enum { X = 522, CW = 8, CX = 578, AX = 532 };
    static const uint8_t arrow[5][2] = {{3,4},{1,4},{0,4},{1,4},{3,4}};
    for(int line=0; line<2; line++){
        for(int y=8*line; y<8*line+8; y++){
            for(int x=X; x<=536; x++) PX(img,x,y) = PX(img, 538 + (x-X)%5, y);
            for(int c=0; c<CW; c++) PX(img,X+c,y) = PX(img,CX+c,y);
        }
        for(int r=0; r<5; r++){
            int y = 8*line + 1 + r;
            /* colore della riga: quello del tratto verticale della C */
            uint8_t col = PX(img, CX+1, y);
            for(int c=arrow[r][0]; c<=arrow[r][1]; c++)
                PX(img, line ? AX+4-c : AX+c, y) = col;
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
