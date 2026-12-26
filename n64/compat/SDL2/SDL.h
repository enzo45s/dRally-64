/* Segnaposto: solo cio' che il codice di gioco usa di SDL, senza SDL. */
#ifndef DR_STUB_SDL_H
#define DR_STUB_SDL_H
#include <stdint.h>
#include <string.h>
static inline uint16_t SDL_SwapLE16(uint16_t x){ return __builtin_bswap16(x); }
static inline uint32_t SDL_SwapLE32(uint32_t x){ return __builtin_bswap32(x); }
uint32_t SDL_GetTicks(void); /* da implementare in n64/ */
static inline float SDL_SwapFloatLE(float f){
    uint32_t u; memcpy(&u,&f,4); u=__builtin_bswap32(u); memcpy(&f,&u,4); return f; }
#endif
