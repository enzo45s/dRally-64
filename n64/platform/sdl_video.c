/* Superfici a 8 bit presentate con l'RDP (CI8 + TLUT). */
#include <libdragon.h>
#include <stdlib.h>
#include <malloc.h>
#include <SDL2/SDL.h>
#include "logo.h"

struct SDL_Window { int dummy; };
struct SDL_Renderer { int dummy; };
struct SDL_Texture { SDL_Surface *s; };

static SDL_Window window; static SDL_Renderer renderer; static SDL_Texture texture;
static SDL_Surface *pending;
static int logical_w = 320, logical_h = 240, mode_w, mode_h;
static uint16_t tlut[256] __attribute__((aligned(16)));
static uint8_t *bounce; /* copia allineata a 8 byte */

/* Ridisegna il riquadro del logo con i colori propri del "64". Solo le righe che
 * a schermo sono davvero quelle del logo; la luminosita' e' quella della rampa
 * del banner, cosi' il 64 sfuma quando sfuma "DEATH RALLY" e non altrimenti. */
static void logo_sopra(const surface_t *src, const uint8_t *pixels, int pitch, int livello){
    static uint16_t tlut_logo[256] __attribute__((aligned(16)));
    int caricata = 0;
    for(int y=0;y<LOGO_H;){
        int n = 0;
        while(y+n < LOGO_H && !memcmp(pixels + pitch*(LOGO_Y+y+n) + LOGO_X, dr_logo_firma[y+n], LOGO_W)) n++;
        if(!n){ y++; continue; }
        if(!caricata){
            memcpy(tlut_logo, tlut, sizeof(tlut_logo));
            for(int i=0;i<LOGO_N;i++){
                int r = dr_logo_col[i][0]*livello/251, g = dr_logo_col[i][1]*livello/251, b = dr_logo_col[i][2]*livello/251;
                if(r > 255) r = 255;
                if(g > 255) g = 255;
                if(b > 255) b = 255;
                tlut_logo[LOGO_BASE+i] = ((r>>3)<<11) | ((g>>3)<<6) | ((b>>3)<<1) | 1;
            }
            data_cache_hit_writeback(tlut_logo, sizeof(tlut_logo));
            rdpq_tex_upload_tlut(tlut_logo, 0, 256);
            caricata = 1;
        }
        rdpq_tex_blit(src, LOGO_X, LOGO_Y+y, &(rdpq_blitparms_t){ .s0 = LOGO_X, .t0 = LOGO_Y+y, .width = LOGO_W, .height = n });
        y += n;
    }
}

/* Zoom indietro per i CRT: la VI ridimensiona l'immagine intera, nulla viene
 * tagliato. La percentuale si sceglie in Configure > Screen Size. */
extern int dr_zoom_percent;
static float zoom_margin(void){ return (100 - dr_zoom_percent) / 200.0f; }  /* per lato */

/* Memoria video: un'area unica presa all'avvio e mai restituita. Prima il
 * passaggio gara -> menu doveva ritrovare due blocchi liberi da 600 KB nello
 * heap, e a volte non li trovava ("Out of memory" a fine gara). display_init
 * chiede i framebuffer con surface_alloc: l'aggancio (--wrap) li ricava sempre
 * da qui: menu 2 x 640x480, gara 3 x 320x200 nel primo dei due posti. */
#define VMEM_POSTO (640*480*2)
static uint8_t *vmem;
static int vmem_usati = -1;          /* >= 0 solo durante display_init */
surface_t __real_surface_alloc(tex_format_t format, uint16_t width, uint16_t height);
surface_t __wrap_surface_alloc(tex_format_t format, uint16_t width, uint16_t height){
    if(vmem_usati < 0) return __real_surface_alloc(format, width, height);
    int passo = TEX_FORMAT_PIX2BYTES(format, width) * height;
    assertf((vmem_usati + 1) * passo <= 2*VMEM_POSTO, "memoria video insufficiente");
    void *p = vmem + vmem_usati++ * passo;
    return surface_make(p, format, width, height, TEX_FORMAT_PIX2BYTES(format, width));
}

/* ...e display_close non deve restituirli allo heap. */
void __real_surface_free(surface_t *surface);
void __wrap_surface_free(surface_t *surface){
    uint8_t *p = surface->buffer;
    if(vmem && p >= vmem && p < vmem + 2*VMEM_POSTO){ memset(surface, 0, sizeof(*surface)); return; }
    __real_surface_free(surface);
}

static rdpq_font_t *font;

static void set_mode(void){
    if(mode_w == logical_w && mode_h == logical_h) return;
    if(mode_w){ rspq_wait(); display_close(); }
    /* In gara il framebuffer e' 320x200 e l'uscita video lo
     * distende su tutto lo schermo 4:3, come il VGA del PC. */
    resolution_t res = logical_w > 320 ? RESOLUTION_640x480
                     : (resolution_t){ .width = 320, .height = 200, .interlaced = INTERLACE_OFF };
    res.overscan_margin = zoom_margin();
    if(!vmem){
        vmem = malloc_uncached_aligned(64, 2*VMEM_POSTO);
        assertf(vmem, "memoria video");
    }
    vmem_usati = 0;
    display_init(res, DEPTH_16_BPP, logical_w > 320 ? 2 : 3, GAMMA_NONE, FILTERS_RESAMPLE);
    vmem_usati = -1;
    if(!font){   /* caricato subito: in piena gara finirebbe in mezzo allo heap */
        font = rdpq_font_load_builtin(FONT_BUILTIN_DEBUG_MONO);
        rdpq_text_register_font(1, font);
    }
    mode_w = logical_w; mode_h = logical_h;
}

void dr_zoom_apply(void){
    if(mode_w) vi_set_borders(vi_calc_borders(4.0f/3.0f, zoom_margin()));
}

SDL_Surface *SDL_CreateRGBSurfaceWithFormatFrom(void *p,int w,int h,int depth,int pitch,Uint32 fmt){
    (void)depth; (void)fmt;
    SDL_Surface *s = calloc(1, sizeof(*s));
    s->format = calloc(1, sizeof(*s->format));
    s->format->palette = calloc(1, sizeof(*s->format->palette));
    s->pixels = p; s->w = w; s->h = h; s->pitch = pitch;
    return s;
}
void SDL_FreeSurface(SDL_Surface *s){ if(s){ free(s->format->palette); free(s->format); free(s); } }
int SDL_SetPaletteColors(SDL_Palette *p,const SDL_Color *c,int first,int n){
    for(int i=0;i<n;i++) p->colors[first+i] = c[i];
    return 0;
}
SDL_Window *SDL_CreateWindow(const char *t,int x,int y,int w,int h,Uint32 f){ return &window; }
SDL_Renderer *SDL_CreateRenderer(SDL_Window *w,int i,Uint32 f){ rdpq_init(); return &renderer; }
SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer *r,SDL_Surface *s){ texture.s = s; return &texture; }
int SDL_RenderCopy(SDL_Renderer *r,SDL_Texture *t,const void *a,const void *b){ pending = t->s; return 0; }
int SDL_RenderSetLogicalSize(SDL_Renderer *r,int w,int h){ logical_w = w; logical_h = h; return 0; }

/* Riquadro di misura (C su in gara): medie su 30 fotogrammi, in millisecondi. */
int dr_show_stats;
int dr_prof_percent(void); void dr_prof_frame(rdpq_font_t *font);
static struct { uint64_t start, end, game, wait, video; int n; float fps, g, w, v, a, rom; uint32_t a0, rom0; } st;
extern uint32_t dr_audio_ticks;

/* Il prossimo fotogramma viene letto da qui invece che dalla superficie. */
static const uint8_t *direct; static int direct_pitch;
void dr_video_direct(const void *p, int pitch){ direct = p; direct_pitch = pitch; }
void dr_video_wait(void){ if(mode_w) rspq_wait(); }

void SDL_RenderPresent(SDL_Renderer *r){
    void dr_audio_update(void); dr_audio_update();
    SDL_Surface *s = pending;
    if(!s) return;
    set_mode();
    uint64_t t0 = get_ticks();
    rspq_wait();   /* l'RDP deve aver finito il fotogramma precedente (e la TLUT) */
    if(st.end) st.game += t0 - st.end;

    void *pixels = direct ? (void *)direct : s->pixels;
    int pitch = direct ? direct_pitch : s->pitch;
    /* il buffer di gara e' 320x200, lo schermo in letterbox 320x240: il blit va centrato */
    int w = direct ? 320 : s->w, h = direct ? 200 : s->h;
    direct = NULL;
    /* Pause e dissolvenze arrivano in un 320x240 con le bande gia'
     * dentro: si prendono le 200 righe centrali */
    if(logical_w <= 320 && h == 240){ pixels = (uint8_t *)pixels + pitch*20; h = 200; }
    if((uintptr_t)pixels & 7){
        /* a 320 il secondo posto dell'area video e' libero: niente allocazioni in gara */
        if(logical_w > 320 && !bounce) bounce = memalign(16, 640*480);
        uint8_t *b = logical_w > 320 ? bounce : CachedAddr(vmem + VMEM_POSTO);
        for(int y=0;y<h;y++) memcpy(b + w*y, (uint8_t *)pixels + pitch*y, w);
        pixels = b; pitch = w;
    }
    for(int y=0;y<h;y++) data_cache_hit_writeback((uint8_t *)pixels + pitch*y, w);

    for(int i=0;i<256;i++){
        SDL_Color c = s->format->palette->colors[i];
        tlut[i] = ((c.r>>3)<<11) | ((c.g>>3)<<6) | ((c.b>>3)<<1) | 1;
    }
    data_cache_hit_writeback(tlut, sizeof(tlut));
    extern volatile unsigned dr_frames; extern volatile uint64_t dr_visible_ms;
    dr_frames++;
    { extern volatile int dr_black; int nero = 1;
      for(int i=0;i<256;i++) if(tlut[i] != 1){ nero = 0; break; }
      /* il conto parte dal primo fotogramma nero, non dall'ultimo disegno */
      if(!nero || !dr_black) dr_visible_ms = get_ticks_ms();
      dr_black = nero; }

    surface_t src = surface_make(pixels, FMT_CI8, w, h, pitch);
    uint64_t t1 = get_ticks();
    surface_t *fb;
    { void dr_audio_update(void); dr_audio_update();
      while(!(fb = display_try_get())) dr_audio_update(); }
    uint64_t t2 = get_ticks();
    rdpq_attach_clear(fb, NULL);
    rdpq_set_mode_standard();
    rdpq_mode_tlut(TLUT_RGBA16);
    rdpq_tex_upload_tlut(tlut, 0, 256);
    { int alto = logical_w > 320 ? logical_h : 200;
      rdpq_tex_blit(&src, (logical_w - w)/2, alto > h ? (alto - h)/2 : 0, NULL); }
    if(dr_logo_ok && w == 640 && h == 480 && logical_w == 640) logo_sopra(&src, pixels, pitch, s->format->palette->colors[0x7f].r);
    int profiling = dr_prof_percent();
    if(profiling >= 0) rdpq_text_printf(NULL, 1, 104, 180, "profilo %d%%", profiling);
    if(dr_show_stats && mode_w == 320){
        extern volatile unsigned dr_fpu_fixes;
        extern unsigned dr_audio_ram_kb, dr_audio_rom;
        extern unsigned dr_carico_pausa_ms, dr_carico_cambio_ms;
        void dr_zona_stato(unsigned *, unsigned *);
        unsigned zl, zm; dr_zona_stato(&zl, &zm);
        heap_stats_t h; sys_get_heap_stats(&h);
        rdpq_text_printf(NULL, 1, 104, 30, "%.1f fps  fpu %u\ngioco %.1f ms\nvideo %.1f\nattesa %.1f\naudio %.1f (rom %.1f)\nRAM libera %d KB + %u\ncampioni %u KB, ROM %u\ncarico: pausa %u, cambio %u ms",
                         st.fps, dr_fpu_fixes, st.g, st.v, st.w, st.a, st.rom, (h.total - h.used)/1024, zl/1024, dr_audio_ram_kb, dr_audio_rom, dr_carico_pausa_ms, dr_carico_cambio_ms);
    }
    /* In gara il gioco riscrive il buffer solo dopo decine di ms: non si aspetta
     * l'RDP. Nei menu (640) lo riscrive subito, quindi si aspetta. */
    if(mode_w == 320) rdpq_detach_show();
    else { rdpq_detach_wait(); display_show(fb); }
    { void dr_audio_update(void); dr_audio_update(); }
    uint64_t t3 = get_ticks();
    st.wait += t2 - t1; st.video += (t1 - t0) + (t3 - t2); st.end = t3;
    if(++st.n == 30){
        float k = 1000.0f / TICKS_PER_SECOND / 30;
        st.g = st.game*k; st.w = st.wait*k; st.v = st.video*k;
        st.a = (dr_audio_ticks - st.a0)*k; st.a0 = dr_audio_ticks;
        extern uint32_t dr_rom_ticks;
        st.rom = (dr_rom_ticks - st.rom0)*k; st.rom0 = dr_rom_ticks;
        st.fps = st.start ? 30.0f * TICKS_PER_SECOND / (float)(t3 - st.start) : 0;
        st.start = t3; st.game = st.wait = st.video = 0; st.n = 0;
    }
    /* dopo display_show: il rapporto usa un altro buffer, che va mostrato dopo */
    if(dr_prof_percent() >= 0){
        unsigned had = dr_frames;
        dr_prof_frame(font);
        if(dr_prof_percent() < 0 && had == dr_frames){ st.end = 0; st.start = 0; st.n = 0; st.game = st.wait = st.video = 0; }
    }
}

void SDL_DestroyTexture(SDL_Texture *t){}
void SDL_DestroyRenderer(SDL_Renderer *r){}
void SDL_DestroyWindow(SDL_Window *w){}
void SDL_ShowWindow(SDL_Window *w){}
Uint32 SDL_GetWindowFlags(SDL_Window *w){ return 0; }
void SDL_SetWindowSize(SDL_Window *w,int a,int b){}
int SDL_ShowCursor(int t){ return 0; }
void SDL_DisableScreenSaver(void){}
int SDL_SetHint(const char *a,const char *b){ return 0; }
int SDL_SetRenderDrawColor(SDL_Renderer *r,int a,int b,int c,int d){ return 0; }
int SDL_RenderClear(SDL_Renderer *r){ return 0; }

int dr_in_race(void){ return mode_w == 320; }
