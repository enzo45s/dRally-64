/* Copia di una riga dello sfondo. Una riga di cache (16 byte) che viene
 * riscritta per intero non va prima letta dalla RAM: la si dichiara "nuova" con
 * l'istruzione Create Dirty Exclusive del VR4300. La sorgente puo' non essere
 * allineata. */
#ifndef DR_COPIA_H
#define DR_COPIA_H
#include <stdint.h>
#include <string.h>

#ifndef DR_RIGA_NUOVA
#define DR_RIGA_NUOVA(p) __asm__ volatile("cache 0x0D, 0(%0)" :: "r"(p) : "memory")
#endif

typedef struct __attribute__((may_alias)) { uint64_t a, b; } dr_riga_t;

static inline void dr_copia(uint8_t *d, const uint8_t *s, int n){
    while(n > 0 && ((uintptr_t)d & 15)){ *d++ = *s++; n--; }
    for(; n >= 16; n -= 16, d += 16, s += 16){
        uint64_t a, b;
        __builtin_memcpy(&a, s, 8);
        __builtin_memcpy(&b, s + 8, 8);
        DR_RIGA_NUOVA(d);
        ((dr_riga_t *)d)->a = a;
        ((dr_riga_t *)d)->b = b;
    }
    while(n-- > 0) *d++ = *s++;
}
#endif
