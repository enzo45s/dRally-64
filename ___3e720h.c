#include "drally.h"

    extern __BYTE__ ___1a202fh[0x13];
	extern __DWORD__ ___199fa0h;
	extern __BYTE__ ___1a2148h;
	extern __DWORD__ ___1a1f3ch_counter;
	extern void_cb ___2432c8h;
	extern __BYTE__ CONFIG_SOUND_TYPE;
	extern __BYTE__ CONFIG_SOUND_IRQ;
	extern __BYTE__ CONFIG_SOUND_DMA;
	extern __DWORD__ CONFIG_SOUND_ADDR;

#if defined(DR_MULTIPLAYER)
#include "drally_structs_fixed.h"
extern __BYTE__ ___1a01e0h[];
extern __BYTE__ ___1a1ef8h[];
extern __BYTE__ ___1866b8h[];
extern __DWORD__ ___19bd60h;
extern __DWORD__ CONNECTION_TYPE;
void ___23488h_cdecl(char *, __DWORD__, __DWORD__);
void ___61278h(void);
void ___623d4h(void);
#endif // DR_MULTIPLAYER

void ___3aaf8h(void);
void ___24ec0h(void);
void ___2fc50h(void);
void ___12200h(void);
void ___12a54h(void);
void ___3d79ch(void);
void ___3e3cch(void);
void ___3e164h(void);
void ___3e1c4h(void);
void ___2415ch(void);
void CONFIG_READ(void);
void CONFIG_WRITE(void);
void ___3d908h(void);
#if defined(DR_CONSOLE)
#include "drmemory.h"
void ___117d4h(void);
void ___3d38ch(void);
void ___605deh_cdecl(__DWORD__, __DWORD__);
void ___606dfh(void);
void __VESA101_SETMODE(void);
extern __POINTER__ ___1a112ch__VESA101_ACTIVESCREEN_PTR;
extern __POINTER__ ___1a1100h__VESA101h_DefaultScreenBuffer;
#endif
void dRally_Sound_release(void);
void menu_main();
void dRally_Sound_init(__BYTE__);

void ___3e720h(void){

	char 	buffer[0x96];

#if defined(DR_MULTIPLAYER)
	racer_t * 	s_6c;
    __DWORD__   ebx;
#endif // DR_MULTIPLAYER
	
	printf("passo ___3e3cch\n");
	___3e3cch();		// read CDROM.INI
	printf("passo ___3e164h\n");
	___3e164h();		// "check" available memory
	printf("passo ___3e1c4h\n");
	___3e1c4h();		// check assets
	___199fa0h = 0;
	memset(___1a202fh, 0, 0x13);
	___1a2148h = 0;
	printf("passo ___2415ch\n");
	___2415ch();
	printf("passo CONFIG_READ\n");
	CONFIG_READ();
    dRally_Sound_init(CONFIG_SOUND_TYPE||!(CONFIG_SOUND_IRQ||CONFIG_SOUND_DMA||CONFIG_SOUND_ADDR)); 
	___2432c8h = &___3aaf8h;
	___1a1f3ch_counter++;
	printf("passo CONFIG_WRITE\n");
	CONFIG_WRITE();
	printf("\nLoading music & effects, please wait...\n");
#if defined(DR_CONSOLE)
	/* Apogee, GT Interactive e Remedy prima del filmato. Lo schermo grande
	 * serve solo qui: si libera subito, il menu lo riprende da se'. */
	printf("passo loghi\n");
	___606dfh();
	__VESA101_SETMODE();
	___605deh_cdecl(60, 0);
	___117d4h();
	___3d38ch();
	___606dfh();
	dRMemory_free(___1a1100h__VESA101h_DefaultScreenBuffer);
	___1a112ch__VESA101_ACTIVESCREEN_PTR = ___1a1100h__VESA101h_DefaultScreenBuffer = 0;
#endif
	printf("passo ___3d908h\n");
	___3d908h();	// play intro

	printf("passo menu_main\n");
	menu_main();

#if defined(DR_MULTIPLAYER)
	if(___19bd60h != 0){

		s_6c = (racer_t *)___1a01e0h;
		ebx = 6;
		strcat(strcat(strcpy(buffer, "-- "), s_6c[D(___1a1ef8h)].name), " has left from Death Rally.");

		if(strcmp((char *)(___1866b8h+0x3b6), "Abort Current Game") == 0){

			___23488h_cdecl(buffer, 0x64, 0x14);
			strcat(strcat(strcpy(buffer, "-- "), s_6c[D(___1a1ef8h)].name), " aborted current netgame.");

			if(CONNECTION_TYPE != 2) ebx = 9;
		}

		___23488h_cdecl(buffer, 0x64, ebx);
		___61278h();
		___623d4h();
		___19bd60h = 0;
		CONNECTION_TYPE = 0;
	}
#endif

	printf("passo ___3d79ch\n");
	___3d79ch();
	printf("passo CONFIG_WRITE\n");
	CONFIG_WRITE();
	printf("passo ___12200h\n");
	___12200h();
	printf("passo ___12a54h\n");
	___12a54h();
	printf("passo ___24ec0h\n");
	___24ec0h();
	printf("passo ___2fc50h\n");
	___2fc50h();
	
    dRally_Sound_release(); 
}
