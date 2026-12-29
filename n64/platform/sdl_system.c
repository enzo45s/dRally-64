/* Tempo, controller (come eventi di tastiera) e audio muto. */
#include <libdragon.h>
#include <stdarg.h>
#include <SDL2/SDL.h>

int SDL_Init(Uint32 f){ return 0; }
int SDL_InitSubSystem(Uint32 f){ return 0; }
void SDL_Quit(void){}
Uint32 SDL_GetTicks(void){ return (Uint32)get_ticks_ms(); }
void dr_audio_update(void);
void SDL_Delay(Uint32 ms){
    uint64_t fine = get_ticks_ms() + ms;
    do {
        dr_audio_update();
        uint64_t ora = get_ticks_ms();
        if(ora >= fine) break;
        wait_ms(fine - ora > 5 ? 5 : fine - ora);
    } while(1);
}
const char *SDL_GetError(void){ return "n/d"; }
void SDL_Log(const char *fmt, ...){
    va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); printf("\n");
}

/* Due mappe: in gara (schermo 320) i tasti di guida, altrove quelli dei menu. */
int dr_in_race(void);
enum { P_UP, P_DOWN, P_LEFT, P_RIGHT, P_A, P_B, P_Z, P_R, P_L, P_START,
       P_CUP, P_CDOWN, P_CLEFT, P_CRIGHT, P_COUNT };
/* In gara si premono i tasti configurati nel gioco (codici DR). L'ordine e'
 * quello di kb_control_t: turbo, clacson, sx, dx, freno, mine, gas, mitra. */
extern const uint32_t ___1a1140h[8];
extern uint8_t dR_Scancodes[SDL_NUM_SCANCODES];
enum { K_TURBO, K_HORN, K_LEFT, K_RIGHT, K_BRAKE, K_MINE, K_GAS, K_GUN, K_STATUS };  /* K_STATUS: TAB, non rimappabile su PC */
static SDL_Scancode bound(int k){
    for(int sc=1; sc<SDL_NUM_SCANCODES; sc++) if(dR_Scancodes[sc] == ___1a1140h[k]) return sc;
    return SDL_SCANCODE_UNKNOWN;
}
/* Assegnazione dei tasti di gara: per ogni azione (DR_A_*) il pulsante. */
#include "../../dr_pad.h"
uint8_t dr_bind[DR_AZIONI] = { P_A, P_B, P_Z, P_R, P_L, P_CDOWN, P_CUP };
static const uint8_t kazione[DR_AZIONI] = { K_GAS, K_BRAKE, K_GUN, K_TURBO, K_MINE, K_HORN, K_STATUS };
static const uint8_t dr_bind_def[DR_AZIONI] = { P_A, P_B, P_Z, P_R, P_L, P_CDOWN, P_CUP };
static const char *const pnomi[P_COUNT] = {
    [P_A]="A", [P_B]="B", [P_Z]="Z", [P_R]="R", [P_L]="L",
    [P_CUP]="C-UP", [P_CDOWN]="C-DOWN", [P_CLEFT]="C-LEFT", [P_CRIGHT]="C-RIGHT" };
static int assegnabile(int p){ return p >= 0 && p < P_COUNT && pnomi[p]; }
const char *dr_bind_nome(int azione){ return pnomi[dr_bind[azione]]; }
void dr_bind_default(void){ memcpy(dr_bind, dr_bind_def, sizeof(dr_bind)); }
/* Il pulsante gia' usato da un'altra azione passa a quella lasciata libera. */
void dr_bind_set(int azione, int p){
    if(!assegnabile(p)) return;
    for(int i=0;i<DR_AZIONI;i++) if(i != azione && dr_bind[i] == p) dr_bind[i] = dr_bind[azione];
    dr_bind[azione] = p;
}
/* In dr.cfg sta nel campo del vecchio joystick PC (gp_accelerate), con una firma. */
uint32_t dr_bind_pack(void){
    uint32_t v = 0xD0000000u;
    for(int i=0;i<DR_AZIONI;i++) v |= (uint32_t)dr_bind[i] << (4*i);
    return v;
}
void dr_bind_unpack(uint32_t v){
    dr_bind_default();
    int n;
    if((v >> 28) == 0xD) n = DR_AZIONI;
    else if((v >> 24) == 0xC5) n = DR_A_STATUS;     /* salvataggio della 1.0: 6 azioni */
    else return;
    uint8_t b[DR_AZIONI]; unsigned usati = 0;
    for(int i=0;i<n;i++){
        b[i] = (v >> (4*i)) & 15;
        if(!assegnabile(b[i]) || (usati & (1u << b[i]))) return;
        usati |= 1u << b[i];
    }
    if(n == DR_A_STATUS){   /* C su se libero, altrimenti il primo pulsante libero */
        static const uint8_t scelte[] = { P_CUP, P_CLEFT, P_CRIGHT, P_CDOWN, P_L, P_R, P_Z, P_B, P_A };
        for(int i=0;;i++) if(!(usati & (1u << scelte[i]))){ b[DR_A_STATUS] = scelte[i]; break; }
    }
    memcpy(dr_bind, b, sizeof(b));
}
static void race_keys(int p, SDL_Scancode out[2]){
    out[0] = out[1] = SDL_SCANCODE_UNKNOWN;
    switch(p){
    case P_UP:    out[0] = SDL_SCANCODE_UP; break;
    case P_DOWN:  out[0] = SDL_SCANCODE_DOWN; break;
    case P_LEFT:  out[0] = bound(K_LEFT); break;
    case P_RIGHT: out[0] = bound(K_RIGHT); break;
    case P_START: out[0] = SDL_SCANCODE_ESCAPE; break;
    }
    for(int i=0;i<DR_AZIONI;i++) if(dr_bind[i] == p) out[0] = kazione[i] == K_STATUS ? SDL_SCANCODE_TAB : bound(kazione[i]);
    if(p == P_A) out[1] = SDL_SCANCODE_RETURN;   /* "press A" nelle finestre */
}
static const SDL_Scancode menu_keys[P_COUNT] = {
    [P_UP] = SDL_SCANCODE_UP, [P_DOWN] = SDL_SCANCODE_DOWN,
    [P_LEFT] = SDL_SCANCODE_LEFT, [P_RIGHT] = SDL_SCANCODE_RIGHT,
    [P_A] = SDL_SCANCODE_RETURN, [P_START] = SDL_SCANCODE_RETURN,
    [P_B] = SDL_SCANCODE_ESCAPE,
};
/* Nomi: l'ultima lettera e' sempre quella che si sta modificando. C su/giu la
 * cambia (A-Z, poi spazio), C destra conferma e ne apre una nuova che parte da
 * A, C sinistra la cancella e si torna alla precedente. Fuori dalla scrittura
 * di un nome, C sinistra/destra sono salvataggio/caricamento rapido (F2/F3). */
static const SDL_Scancode letters[27] = {
#define L(x) SDL_SCANCODE_##x
    L(A),L(B),L(C),L(D),L(E),L(F),L(G),L(H),L(I),L(J),L(K),L(L),L(M),
    L(N),L(O),L(P),L(Q),L(R),L(S),L(T),L(U),L(V),L(W),L(X),L(Y),L(Z),L(SPACE)
#undef L
};
enum { W_IDLE = -1, W_TYPING = -2 };   /* TYPING: nome iniziato, nessuna lettera nostra */
static int letter = W_IDLE;            /* >= 0: lettera modificabile */
static uint8_t typed[32];              /* le lettere messe finora, per tornare indietro */
static int depth;

static SDL_Event queue[64];
static unsigned head, tail, held;
static SDL_Scancode sent[P_COUNT][2];

static void push(Uint32 type, SDL_Scancode sc){
    if(!sc || tail - head >= 64) return;
    SDL_Event *e = &queue[tail++ % 64];
    e->type = type; e->key.keysym.scancode = sc;
}
static void tap(SDL_Scancode sc){ push(SDL_KEYDOWN, sc); push(SDL_KEYUP, sc); }

static void new_letter(int l){
    letter = l;
    if(depth < (int)sizeof(typed)) typed[depth++] = l;
    tap(letters[l]);
}
static void wheel(int step){
    if(letter < 0){ new_letter(step > 0 ? 0 : 25); return; }
    tap(SDL_SCANCODE_BACKSPACE);
    letter = (letter + step + 27) % 27;
    if(depth) typed[depth-1] = letter;
    tap(letters[letter]);
}
static void erase_letter(void){
    tap(SDL_SCANCODE_BACKSPACE);
    if(letter == W_IDLE) return;
    if(depth) depth--;
    letter = depth ? typed[depth-1] : W_TYPING;
}

static Uint32 repeat_at[P_COUNT];

/* Come la ripetizione della tastiera PC, nei menu: i cursori scorrono tenendo
 * premuto. Sinistra/destra circa 25 passi al secondo, su/giu piu' lento. */
static void autorepeat(void){
    if(dr_in_race()) return;
    Uint32 now = SDL_GetTicks();
    for(int i = P_UP; i <= P_RIGHT; i++){
        if(!(held & (1u << i)) || !sent[i][0] || (Sint32)(now - repeat_at[i]) < 0) continue;
        push(SDL_KEYDOWN, sent[i][0]);
        repeat_at[i] = now + (i >= P_LEFT ? 40 : 150);
    }
}

/* Attesa di un pulsante per la schermata dei controlli: finche' e' attiva il
 * pad non genera tasti di menu. -1 niente ancora, -2 annullato con Start. */
static int cattura, catturato;
void dr_pad_cattura(void){ cattura = 1; catturato = -1; }
int dr_pad_catturato(void){ if(catturato != -1) cattura = 0; return catturato; }
/* finestra "abort race": vi funzionano le combinazioni di L e R */
int dr_abort_popup;
int dr_pad_uscita(void){
    unsigned m = (1u << P_L) | (1u << P_R) | (1u << P_B);
    return (held & m) == m;
}

static void poll_pad(void){
    joypad_poll();
    joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1);
    joypad_buttons_t b = in.btn;
    extern volatile unsigned dr_polls; void dr_dump(const char *, uint32_t);
    dr_polls++;
    /* L + R + Z nella finestra di abbandono: schermata di diagnostica a
     * richiesta. Non in corsa: sono mine, turbo e mitra, si premono insieme. */
    if(b.l && b.r && b.z && dr_abort_popup && dr_in_race()) dr_dump("Diagnostica richiesta (L+R+Z)", 0);
    unsigned now = 0;
#define SET(p,c) if(c) now |= 1u << (p)
    SET(P_UP,    b.d_up    || in.stick_y >  40);
    SET(P_DOWN,  b.d_down  || in.stick_y < -40);
    SET(P_LEFT,  b.d_left  || in.stick_x < -25);
    SET(P_RIGHT, b.d_right || in.stick_x >  25);
    SET(P_A, b.a); SET(P_B, b.b); SET(P_Z, b.z); SET(P_R, b.r); SET(P_L, b.l);
    SET(P_START, b.start); SET(P_CUP, b.c_up); SET(P_CDOWN, b.c_down);
    SET(P_CLEFT, b.c_left); SET(P_CRIGHT, b.c_right);
    int race = dr_in_race();
    if(cattura){
        unsigned nuovi = now & ~held;
        for(int i=0;i<P_COUNT;i++){
            if(catturato == -1 && (nuovi & (1u << i))){
                if(i == P_START) catturato = -2;
                else if(assegnabile(i)) catturato = i;
            }
            if((held & ~now) & (1u << i)) for(int k=0;k<2;k++){ push(SDL_KEYUP, sent[i][k]); sent[i][k] = 0; }
        }
        held = now;
        return;
    }
    unsigned lr = (1u << P_L) | (1u << P_R);
    for(int i=0;i<P_COUNT;i++){
        unsigned m = 1u << i;
        if(!((now ^ held) & m)) continue;
        if(!(now & m)){
            for(int k=0;k<2;k++){ push(SDL_KEYUP, sent[i][k]); sent[i][k] = 0; }
            continue;
        }
        /* diagnostica nascosta: L+R+C su (fps) o C sinistra (profilo) */
        if(race && dr_abort_popup && (now & lr) == lr && i == P_CUP){ extern int dr_show_stats; dr_show_stats ^= 1; }
        else if(race && dr_abort_popup && (now & lr) == lr && i == P_CLEFT){ extern void dr_prof_toggle(void); dr_prof_toggle(); }
        else if(!race && i == P_CUP) wheel(1);
        else if(!race && i == P_CDOWN) wheel(-1);
        else if(!race && i == P_CRIGHT){
            if(letter != W_IDLE) new_letter(0);
            else { sent[i][0] = SDL_SCANCODE_F3; push(SDL_KEYDOWN, sent[i][0]); }
        }
        else if(!race && i == P_CLEFT){
            if(letter != W_IDLE) erase_letter();
            else {
                tap(SDL_SCANCODE_BACKSPACE);
                sent[i][0] = SDL_SCANCODE_F2; push(SDL_KEYDOWN, sent[i][0]);
            }
        }
        else {
            if(race) race_keys(i, sent[i]);
            else { sent[i][0] = menu_keys[i]; sent[i][1] = 0; }
            for(int k=0;k<2;k++) push(SDL_KEYDOWN, sent[i][k]);
            if(i == P_A || i == P_START || i == P_B){ letter = W_IDLE; depth = 0; }
            repeat_at[i] = SDL_GetTicks() + 400;
        }
    }
    held = now;
}

/* Chiudendo una finestra di gara il gioco azzera kmap: i tasti che si stanno
 * ancora tenendo premuti vanno ridati, altrimenti A tornando in pista non
 * accelera. Start e Invio esclusi, per non riaprire o chiudere finestre. */
void dr_pad_riprendi(void){
    extern uint8_t kmap[];
    for(int i=0;i<P_COUNT;i++){
        if(i == P_START || !(held & (1u << i))) continue;
        for(int k=0;k<2;k++)
            if(sent[i][k] && sent[i][k] != SDL_SCANCODE_RETURN) kmap[dR_Scancodes[sent[i][k]]] = 1;
    }
}

/* Il gioco tiene solo l'ultimo tasto, e il rilascio lo azzera: dopo una
 * pressione, l'evento seguente (anche il rilascio) aspetta 40 ms. */
int SDL_PollEvent(SDL_Event *e){
    static Uint32 last_down;
    static int after_down;
    if(head == tail) poll_pad();
    if(head == tail) autorepeat();
    if(head == tail) return 0;
    if(after_down && SDL_GetTicks() - last_down < 40) return 0;
    *e = queue[head++ % 64];
    after_down = e->type == SDL_KEYDOWN;
    if(after_down) last_down = SDL_GetTicks();
    return 1;
}

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *d,int cap,const SDL_AudioSpec *want,SDL_AudioSpec *got,int allow){
    if(got && want) *got = *want;
    void dr_audio_open(void); dr_audio_open();
    return 1;
}
void SDL_PauseAudioDevice(SDL_AudioDeviceID d,int p){}
void SDL_CloseAudioDevice(SDL_AudioDeviceID d){}
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction f,const char *n,void *d){ return NULL; }
