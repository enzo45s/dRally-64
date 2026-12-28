#include "drally.h"

	extern __BYTE__ ___196e68h[];
	extern int * ___243314h;	// [3601]
	extern int CURRENT_VIEWPORT_X;
	extern __POINTER__ BACKBUFFER;
	extern __BYTE__ * VGA13_ACTIVESCREEN;

// DRUGGED (effetto fungo)
/* Riscrittura con lo stesso risultato byte per byte: le globali stanno in
 * variabili locali e i pixel si copiano senza scambiare i byte. */
typedef struct __attribute__((packed, may_alias)) { __WORD__ v; } px2;

void race___454ach(void){

	__DWORD__ 	ebx, ecx, esi, col, row, step;
	int 		i, j, k, l, m, n, edi;

	D(___196e68h) += 3;
	D(___196e68h) %= 360;

	const __DWORD__ phase = D(___196e68h);
	const int *const tab = ___243314h;
	const int vx = CURRENT_VIEWPORT_X;
	__BYTE__ *const screen = VGA13_ACTIVESCREEN;
	const __BYTE__ *const back = BACKBUFFER+0x60;

	n = -1;
	while(++n < 0xc8) memcpy(screen+0x140*n, back+0x200*n, vx);

	k = (0x140-vx)/2;
	step = 2*(tab[phase+125]+2000);
	const int dm = 2*(tab[2*phase]+2000);

	m = phase;
	j = -1;
	while(++j < 100){

		m += dm;
		m %= 0x5a000;

		ebx = phase+0x4b;
		ecx = 0x100*tab[2*phase+j+1];

		__BYTE__ *dst = screen+0x280*j+vx;

		i = -1;
		while(++i < k){

			if(++ebx >= 360) ebx %= 360;

			esi = 0x100*tab[ebx]+m;
			l = tab[((int)esi>>0xa)+360]>>7;
			edi = tab[((int)ecx>>0xa)+360]>>8;
			col = edi+vx+2*i;

			ecx += step;
			ecx %= 0x5a000;

			row = l+2*j;

			if(((int)col < vx)||((int)col >= 0x13f)||((int)row < 0)||((int)row >= 0xc7)){

				((px2 *)(dst+2*i))->v = 0;
				((px2 *)(dst+2*i+0x140))->v = 0;
			}
			else {

				const __BYTE__ *src = back+0x200*(int)row+vx+2*i+edi;
				((px2 *)(dst+2*i))->v = ((const px2 *)src)->v;
				((px2 *)(dst+2*i+0x140))->v = ((const px2 *)(src+0x200))->v;
			}
		}
	}
}
