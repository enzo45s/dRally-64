#include "drally.h"
#include "drally_keyboard.h"
#include "sfx.h"
#include "drally_fonts.h"

	extern __DWORD__ ___24cc58h_msx_volume;
	extern __DWORD__ ___24cc54h_sfx_volume;
	extern __BYTE__ ___196a84h[];
	extern __POINTER__ ___1a1138h__VESA101_BACKGROUND;
	extern __POINTER__ ___1a112ch__VESA101_ACTIVESCREEN_PTR;
	extern __BYTE__ ___185c0bh[];
	extern __POINTER__ ___1a1108h;
	extern __POINTER__ ___1a1ea4h;
#if defined(DR_MULTIPLAYER)
	extern __DWORD__ ___19bd60h;
#endif // DR_MULTIPLAYER
	extern __POINTER__ ___1a1ebch;
	extern __BYTE__ ___185ba9h[];
	extern __POINTER__ ___1a10cch;
	extern __DWORD__ ___19bd58h_gamepad;
	extern __BYTE__ ___1866b8h[];
	extern __BYTE__ ___185a5ch[];
	extern __BYTE__ ___185b58h[];

void ___13710h(__DWORD__, __DWORD__);
void ___12cb8h__VESA101_PRESENTSCREEN(void);
__DWORD__ ___146c4h_cdecl(__DWORD__);
void ___13248h_cdecl(__DWORD__, __DWORD__ ,__DWORD__, __DWORD__, __DWORD__);
void ___12e78h_cdecl(__BYTE__ * A1, font_props_t * A2, const char * A3, __DWORD__ dst_off);
__BYTE__ ___5994ch(void);
void ___1398ch__VESA101_PRESENTRECTANGLE(__DWORD__ offset, __POINTER__ src, __DWORD__ w, __DWORD__ h);
char * itoa_watcom106(int value, char * buffer, int radix);
int ___1f094h_cdecl(const char * A1);
void dRally_Sound_setMusicVolume(int vol);
void ___2ab50h(void);
void dRally_Sound_setEffectsVolume(int vol);
void dRally_Sound_pushEffect(__BYTE__ channel, __BYTE__ n, __DWORD__ unk, __DWORD__ a0, __DWORD__ a1, __DWORD__ a2);
void CONFIG_WRITE();
void ___596f0h(void);
#if defined(DR_MULTIPLAYER)
void ___23758h(void);
#endif // DR_MULTIPLAYER
void menu___204fch(void);
#if defined(DR_GAMEPAD)
void ___210b4h(void);
void ___217b0h(void);
void ___59db8h(void);
#endif // DR_GAMEPAD

static int helper_volume(int val){

	if(val < 0) val += 0x1ff;

	return val>>9;
}

static int helper_volume2(const char * label, int vol, void (*vol_cb)(int)){

	int 		i, j;
	__BYTE__ 	px, scankey;
	__DWORD__ 	eax;
	__BYTE__ 	esp[0xc];

	___13710h(3, 0);
	___13248h_cdecl(0xd6, 0xda, 0x14a, 0x46, 1);
	___12e78h_cdecl(___1a1108h, (font_props_t *)___185c0bh, label, 0x235e0);

	j = -1;
	while(++j < 0x18){

		i = -1;
		while(++i < 0xac){

			if((px = read_b(___1a1ea4h+0xac*j+i)) != 0) write_b(___1a112ch__VESA101_ACTIVESCREEN_PTR+160314+0x280*j+i, px);
		}
	}

	___12cb8h__VESA101_PRESENTSCREEN();

	scankey = 0;
	while(1){

		if((scankey == DR_SCAN_KP_ENTER)||(scankey == DR_SCAN_ESCAPE)||(D(___196a84h) != 0)) break;
		scankey = ___5994ch();
		
		if((scankey == DR_SCAN_LEFT)&&(vol > 0)) vol -= 2;
		if((scankey == DR_SCAN_KP_4)&&(vol > 0)) vol -= 2;
		if((scankey == DR_SCAN_RIGHT)&&(vol < 128)) vol += 2;
		if((scankey == DR_SCAN_KP_6)&&(vol < 128)) vol += 2;

#if defined(DR_MULTIPLAYER)
		if((scankey == DR_SCAN_F1)&&(___19bd60h != 0)) ___23758h();
#endif // DR_MULTIPLAYER

		j = -1;
		while(++j < 30) memset(___1a112ch__VESA101_ACTIVESCREEN_PTR+0x280*(246+j)+220, 0xc4, 275);

		j = -1;
		while(++j < 24){

			i = -1;
			while(++i < 172){

				if((px = read_b(___1a1ea4h+172*j+i)) != 0) write_b(___1a112ch__VESA101_ACTIVESCREEN_PTR+160314+0x280*j+i, px);
			}
		}

		j = -1;
		while(++j < 24){

			i = -1;
			while(++i < 10){

				if((px = read_b(___1a1ebch+10*j+i)) != 0) write_b(___1a112ch__VESA101_ACTIVESCREEN_PTR+vol+160329+0x280*j+i, px);
			}
		}

		___1398ch__VESA101_PRESENTRECTANGLE(vol+160327, ___1a112ch__VESA101_ACTIVESCREEN_PTR+vol+160327, 14, 24);
		eax = ___1f094h_cdecl(strcat(itoa_watcom106(100*vol/128, esp, 10), "%"));
		___12e78h_cdecl(___1a10cch, (font_props_t *)___185ba9h, esp, 157109-eax);
		___1398ch__VESA101_PRESENTRECTANGLE(157024, ___1a112ch__VESA101_ACTIVESCREEN_PTR+157024, 120, 32);
		vol_cb(0x200*vol);
		___2ab50h();
	
		if(scankey == DR_SCAN_ENTER) break;
	}

	return vol;
}

#if defined(DR_CONSOLE)
/* Cursore per la dimensione dell'immagine, con la grafica di quello del volume.
 * L'effetto si vede subito; il valore resta in SRAM. */
extern int dr_zoom_percent;
void dr_zoom_apply(void);
void dr_zoom_save(void);

#define ZOOM_MIN 85
#define ZOOM_MAX 100

static void helper_screen_size(void){

	int 		i, j, knob;
	__BYTE__ 	px, scankey;
	__DWORD__ 	eax;
	__BYTE__ 	esp[0xc];

	___13710h(3, 0);
	___13248h_cdecl(0xd6, 0xda, 0x14a, 0x46, 1);
	___12e78h_cdecl(___1a1108h, (font_props_t *)___185c0bh, "Adjust screen size:", 0x235e0);
	___12cb8h__VESA101_PRESENTSCREEN();

	scankey = 0;
	while(1){

		scankey = ___5994ch();

		if(((scankey == DR_SCAN_LEFT)||(scankey == DR_SCAN_KP_4))&&(dr_zoom_percent > ZOOM_MIN)){ dr_zoom_percent--; dr_zoom_apply(); }
		if(((scankey == DR_SCAN_RIGHT)||(scankey == DR_SCAN_KP_6))&&(dr_zoom_percent < ZOOM_MAX)){ dr_zoom_percent++; dr_zoom_apply(); }

		knob = 128*(dr_zoom_percent-ZOOM_MIN)/(ZOOM_MAX-ZOOM_MIN);

		j = -1;
		while(++j < 30) memset(___1a112ch__VESA101_ACTIVESCREEN_PTR+0x280*(246+j)+220, 0xc4, 275);

		j = -1;
		while(++j < 24){

			i = -1;
			while(++i < 172){

				if((px = read_b(___1a1ea4h+172*j+i)) != 0) write_b(___1a112ch__VESA101_ACTIVESCREEN_PTR+160314+0x280*j+i, px);
			}
		}

		j = -1;
		while(++j < 24){

			i = -1;
			while(++i < 10){

				if((px = read_b(___1a1ebch+10*j+i)) != 0) write_b(___1a112ch__VESA101_ACTIVESCREEN_PTR+knob+160329+0x280*j+i, px);
			}
		}

		___1398ch__VESA101_PRESENTRECTANGLE(knob+160327, ___1a112ch__VESA101_ACTIVESCREEN_PTR+knob+160327, 14, 24);
		eax = ___1f094h_cdecl(strcat(itoa_watcom106(dr_zoom_percent, esp, 10), "%"));
		___12e78h_cdecl(___1a10cch, (font_props_t *)___185ba9h, esp, 157109-eax);
		___12cb8h__VESA101_PRESENTSCREEN();
		___2ab50h();

		if((scankey == DR_SCAN_ENTER)||(scankey == DR_SCAN_KP_ENTER)||(scankey == DR_SCAN_ESCAPE)||(D(___196a84h) != 0)) break;
	}

	dr_zoom_save();
}
#endif

#if defined(DR_CONSOLE)
/* "Configure Controls": usa il riquadro e il carattere del vecchio "Define
 * Keyboard" (menu 6), con 8 righe. */
#include "dr_pad.h"
int ___1f094h_cdecl(const char *);
void ___1f6e4h(void);

static void controls_row(int r, const char *nome, const char *tasto){
	char *out = (char *)___1866b8h + 6*450 + 50*r;
	int n = snprintf(out, 50, "%s", nome);
	if(tasto){
		int spazio = ___1f094h_cdecl(" ");
		int gap = 330 - ___1f094h_cdecl(nome);
		while(gap >= spazio && n < 40){ out[n++] = ' '; gap -= spazio; }
		while(gap > 0 && n < 41){ out[n++] = (char)0xfa; gap--; }
		snprintf(out+n, 50-n, "%s", tasto);
	}
}

static void helper_controls(void){

	static const char *const nome[DR_AZIONI] = { "Accelerate", "Brake", "Machine Gun", "Turbo Boost", "Drop Mine", "Horn" };
	int i, opt;

	D(___185a5ch+6*0x1c+0x00) = DR_AZIONI + 2;				/* righe */
	D(___185a5ch+6*0x1c+0x14) = 26 + 28*(DR_AZIONI + 2);	/* altezza */
	D(___185a5ch+6*0x1c+0x18) = 0;							/* riga scelta */
	for(i=0;i<9;i++) ___185b58h[6*9+i] = i < DR_AZIONI + 2;
	___1f6e4h();

	while(D(___196a84h) == 0){

		for(i=0;i<DR_AZIONI;i++) controls_row(i, nome[i], dr_bind_nome(i));
		controls_row(DR_AZIONI, "Restore Defaults", 0);
		controls_row(DR_AZIONI+1, "Previous Menu", 0);

		memcpy(___1a112ch__VESA101_ACTIVESCREEN_PTR+0x280*84, ___1a1138h__VESA101_BACKGROUND+0x280*84, 0x280*283);
		___13710h(6, 1);
		___12cb8h__VESA101_PRESENTSCREEN();

		opt = (int)___146c4h_cdecl(6);
		if(opt < 0 || opt == DR_AZIONI+1) break;
		if(opt == DR_AZIONI){ dr_bind_default(); continue; }

		___13710h(6, 0);
		___13248h_cdecl(0x40, 0xd0, 0x200, 0x46, 1);
		___12e78h_cdecl(___1a1108h, (font_props_t *)___185c0bh, "Press a button, or START to cancel...", 0x280*0xed+150);
		___12cb8h__VESA101_PRESENTSCREEN();

		dr_pad_cattura();
		while((i = dr_pad_catturato()) == -1 && D(___196a84h) == 0){ ___2ab50h(); ___5994ch(); ___12cb8h__VESA101_PRESENTSCREEN(); }
		if(i >= 0){
			dr_bind_set(opt, i);
			dRally_Sound_pushEffect(1, SFX_CLICK_1, 0, ___24cc54h_sfx_volume, 0x28000, 0x8000);
		}
	}
}
#endif

// CONFIGURE
void menu___218b4h(void){

	int		opt, msx_vol, sfx_vol;


	msx_vol = helper_volume(___24cc58h_msx_volume);
	sfx_vol = helper_volume(___24cc54h_sfx_volume);
#if defined(DR_CONSOLE)
	B(___185b58h+3*9+3) = 1;	/* "Configure Controls" sempre attiva */
#endif

	while(1){

		if(D(___196a84h) != 0) break;

		memcpy(___1a112ch__VESA101_ACTIVESCREEN_PTR+0x280*84, ___1a1138h__VESA101_BACKGROUND+0x280*84, 0x280*283);
		___13710h(0, 0);
		___13710h(3, 1);
		___12cb8h__VESA101_PRESENTSCREEN();

		switch((opt = ___146c4h_cdecl(3))){
		case 0: // MUSIC VOLUME
			___24cc58h_msx_volume = 0x200*(msx_vol = helper_volume2("Adjust music volume:", msx_vol, &dRally_Sound_setMusicVolume));
			dRally_Sound_pushEffect(1, SFX_CLICK_1, 0, ___24cc54h_sfx_volume, 0x28000, 0x8000);
			break;
		case 1: // EFFECT VOLUME
			___24cc54h_sfx_volume = 0x200*(sfx_vol = helper_volume2("Adjust effect volume:", sfx_vol, &dRally_Sound_setEffectsVolume));
			dRally_Sound_pushEffect(1, SFX_CLICK_1, 0, ___24cc54h_sfx_volume, 0x28000, 0x8000);
			break;
		case 2: // DEFINE KEYBOARD
#if defined(DR_CONSOLE)
			helper_screen_size();	// al suo posto: SCREEN SIZE
			dRally_Sound_pushEffect(1, SFX_CLICK_1, 0, ___24cc54h_sfx_volume, 0x28000, 0x8000);
#else
			menu___204fch();
#endif
			break;
		case 3:	// DEFINE GAMEPAD/JOYSTICK
#if defined(DR_CONSOLE)
			helper_controls();	// al suo posto: CONFIGURE CONTROLS
#endif
#if defined(DR_GAMEPAD)
			___210b4h();
#endif // DR_GAMEPAD
			break;
		case 4: // GAMEPAD/JOYSTICK
#if defined(DR_GAMEPAD)
			___19bd58h_gamepad = !___19bd58h_gamepad;

			if(___19bd58h_gamepad == 1){

				___59db8h();

				if(___19bd58h_gamepad == 0) ___217b0h();
				
				___596f0h();
				strcpy(___1866b8h+0x60e, "Gamepad/Joystick Enabled");
				B(___185b58h+3*9+3) = 1;
			}

			if(___19bd58h_gamepad == 0){
				
				B(___185b58h+3*9+3) = 0;
				strcpy(___1866b8h+0x60e, "Gamepad/Joystick Disabled");
			}
#endif // DR_GAMEPAD
			break;
		case 5: // PREVIOUS MENU
			opt = -1;
			D(___185a5ch+0x6c) = 0;

			while(B(___185b58h+D(___185a5ch+0x6c)+0x1b) == 0){

				if((int)D(___185a5ch+0x6c) >= (int)(D(___185a5ch+0x54)-1)){

					D(___185a5ch+0x6c) = 0;
				}
				else {

					D(___185a5ch+0x6c)++;
				}
			}
			break;
		default:
			break;
		}

		if(opt == -1) break;
	}

	CONFIG_WRITE();
}
