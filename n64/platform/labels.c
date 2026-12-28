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
