/* Sottoinsieme di SDL2 usato da dRally, realizzato su libdragon (n64/platform). */
#ifndef DR_N64_SDL_H
#define DR_N64_SDL_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef uint8_t Uint8; typedef uint16_t Uint16; typedef uint32_t Uint32; typedef int32_t Sint32;
static inline uint16_t SDL_SwapLE16(uint16_t x){ return __builtin_bswap16(x); }
static inline uint32_t SDL_SwapLE32(uint32_t x){ return __builtin_bswap32(x); }
static inline float SDL_SwapFloatLE(float f){
    uint32_t u; memcpy(&u,&f,4); u=__builtin_bswap32(u); memcpy(&f,&u,4); return f; }
#define SDL_memset memset

/* sistema */
#define SDL_INIT_AUDIO 0x10
#define SDL_INIT_VIDEO 0x20
int SDL_Init(Uint32 f); int SDL_InitSubSystem(Uint32 f); void SDL_Quit(void);
Uint32 SDL_GetTicks(void); void SDL_Delay(Uint32 ms);
const char *SDL_GetError(void); void SDL_Log(const char *fmt, ...);

/* video */
typedef struct { Uint8 r,g,b,a; } SDL_Color;
typedef struct { SDL_Color colors[256]; } SDL_Palette;
typedef struct { SDL_Palette *palette; } SDL_PixelFormat;
typedef struct SDL_Surface { SDL_PixelFormat *format; int w,h,pitch; void *pixels; } SDL_Surface;
typedef struct SDL_Window SDL_Window; typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Texture SDL_Texture;
#define SDL_PIXELFORMAT_INDEX8 1
#define SDL_DISABLE 0
#define SDL_WINDOWPOS_CENTERED 0
#define SDL_WINDOW_HIDDEN 8
#define SDL_RENDERER_SOFTWARE 1
#define SDL_RENDERER_ACCELERATED 2
#define SDL_HINT_RENDER_SCALE_QUALITY "q"
SDL_Surface *SDL_CreateRGBSurfaceWithFormatFrom(void *p,int w,int h,int depth,int pitch,Uint32 fmt);
void SDL_FreeSurface(SDL_Surface *s);
int SDL_SetPaletteColors(SDL_Palette *p,const SDL_Color *c,int first,int n);
SDL_Window *SDL_CreateWindow(const char *t,int x,int y,int w,int h,Uint32 f);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w,int i,Uint32 f);
SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *r,SDL_Surface *s);
int SDL_RenderCopy(SDL_Renderer *r,SDL_Texture *t,const void *a,const void *b);
void SDL_RenderPresent(SDL_Renderer *r);
int SDL_RenderSetLogicalSize(SDL_Renderer *r,int w,int h);
void SDL_DestroyTexture(SDL_Texture *t); void SDL_DestroyRenderer(SDL_Renderer *r);
void SDL_DestroyWindow(SDL_Window *w); void SDL_ShowWindow(SDL_Window *w);
Uint32 SDL_GetWindowFlags(SDL_Window *w); void SDL_SetWindowSize(SDL_Window *w,int a,int b);
int SDL_ShowCursor(int t); void SDL_DisableScreenSaver(void); int SDL_SetHint(const char *a,const char *b);
int SDL_SetRenderDrawColor(SDL_Renderer *r,int a,int b,int c,int d); int SDL_RenderClear(SDL_Renderer *r);

/* input: i valori dei codici sono interni a questo port */
typedef int SDL_Scancode;
#define SDL_NUM_SCANCODES 256
#include "scancodes.h"
#define SDL_QUIT 1
#define SDL_KEYDOWN 2
#define SDL_KEYUP 3
typedef struct { Uint32 type; struct { struct { SDL_Scancode scancode; } keysym; } key; } SDL_Event;
int SDL_PollEvent(SDL_Event *e);

/* audio: per ora muto */
typedef Uint32 SDL_AudioDeviceID;
typedef void (*SDL_AudioCallback)(void *u, Uint8 *stream, int len);
typedef struct { int freq; Uint16 format; Uint8 channels; Uint8 silence; Uint16 samples; Uint16 padding;
    Uint32 size; SDL_AudioCallback callback; void *userdata; } SDL_AudioSpec;
#define AUDIO_S16 0x8010
#define AUDIO_S16SYS 0x9010
#define AUDIO_F32 0x8120
typedef struct SDL_Thread SDL_Thread; typedef int (*SDL_ThreadFunction)(void *);
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *d,int cap,const SDL_AudioSpec *want,SDL_AudioSpec *got,int allow);
void SDL_PauseAudioDevice(SDL_AudioDeviceID d,int p); void SDL_CloseAudioDevice(SDL_AudioDeviceID d);
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction f,const char *n,void *d);
#endif
