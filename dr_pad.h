/* Tasti di gara riassegnabili. */
#ifndef DR_PAD_H
#define DR_PAD_H
#include <stdint.h>
enum { DR_A_GAS, DR_A_FRENO, DR_A_MITRA, DR_A_TURBO, DR_A_MINA, DR_A_CLACSON, DR_A_STATUS, DR_AZIONI };
const char *dr_bind_nome(int azione);
void dr_bind_default(void);
void dr_bind_set(int azione, int pulsante);
uint32_t dr_bind_pack(void);
void dr_bind_unpack(uint32_t v);
void dr_pad_cattura(void);
int dr_pad_catturato(void);
int dr_pad_uscita(void);
void dr_pad_riprendi(void);
extern int dr_abort_popup;
#endif
