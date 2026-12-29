/* Il "64" ha colori propri, fuori dalla palette del gioco: nel riquadro del logo
 * le voci LOGO_BASE.. indicano questi, e la loro luminosita' segue la rampa del
 * banner (voce 0x7F). Vedi logo.c e sdl_video.c. */
#ifndef DR_LOGO_H
#define DR_LOGO_H
#include <stdint.h>
enum { LOGO_X = 548, LOGO_Y = 8, LOGO_W = 92, LOGO_H = 55, LOGO_BASE = 0xe0, LOGO_N = 32 };
extern int dr_logo_ok;
extern uint8_t dr_logo_firma[LOGO_H][LOGO_W];	/* per riconoscere il logo a schermo */
extern uint8_t dr_logo_col[LOGO_N][3];
#endif
