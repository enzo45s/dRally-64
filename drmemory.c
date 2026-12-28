#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "drmemory.h"
#if defined(DR_CONSOLE)
#include <malloc.h>
#endif


typedef enum MEM_TYPE {
    NO_MEMORY, DOS4G_MEMORY
} MemoryType;

#pragma pack(1)

typedef struct AllocBase {
    __POINTER__     linear;     // +0
    __DWORD__       nbytes;     // +4
} AllocBase;

typedef struct AllocEntry {
	__BYTE__ 	    type;		// +0
	__POINTER__     linear;		// +1
	__DWORD__ 	    nbytes;		// +5
	__DWORD__ 	    handle;		// +9
	__WORD__ 	    selector;	// +0dh
	__WORD__ 	    segment;	// +0fh
	__BYTE__ 	    lock;		// +11h
} AllocEntry;

#define MEM_REGISTRY_SIZE   0x10000

static AllocBase ___24ccb0h;

#if defined(DR_CONSOLE)
/* N64: il gioco ha una sua zona di memoria. La grafica dei menu (quasi 4 MB) e
 * i buffer della gara la usano a turno; schermo, audio e libreria stanno fuori
 * e non possono spezzarla. Quello che non ci sta va nella memoria comune.
 * Primo posto libero che basta; i blocchi liberi vicini si riuniscono. */
#ifndef ZONA
#define ZONA    (3328*1024)
#endif
#define MINIMO  4096            /* i pezzi piccoli stanno nella memoria comune */
typedef struct blk { size_t size; struct blk *next; size_t used, pad; } blk_t;
static blk_t *zona;
static char *zona_fine;

static void zona_init(void){
    if(!(zona = memalign(16, ZONA))) return;
    zona->size = ZONA - sizeof(blk_t); zona->next = 0; zona->used = 0;
    zona_fine = (char *)zona + ZONA;
}
void *dr_zona_alloc(size_t n){
    n = (n + 15) & ~(size_t)15;
    for(blk_t *b = zona; b; b = b->next){
        if(b->used || b->size < n) continue;
        if(b->size >= n + sizeof(blk_t) + 16){
            blk_t *r = (blk_t *)((char *)(b + 1) + n);
            r->size = b->size - n - sizeof(blk_t); r->next = b->next; r->used = 0;
            b->next = r; b->size = n;
        }
        b->used = 1;
        return b + 1;
    }
    return 0;
}
/* libera p; 0 se non e' della zona */
int dr_zona_free(void *p){
    if(!zona || (char *)p < (char *)zona || (char *)p >= zona_fine) return 0;
    blk_t *prima = 0;
    for(blk_t *b = zona; b; prima = b, b = b->next){
        if((void *)(b + 1) != p) continue;
        b->used = 0;
        if(b->next && !b->next->used){ b->size += sizeof(blk_t) + b->next->size; b->next = b->next->next; }
        if(prima && !prima->used){ prima->size += sizeof(blk_t) + b->size; prima->next = b->next; }
        break;
    }
    return 1;
}
void dr_zona_stato(unsigned *libera, unsigned *maggiore){
    *libera = *maggiore = 0;
    for(blk_t *b = zona; b; b = b->next) if(!b->used){
        *libera += b->size;
        if(b->size > *maggiore) *maggiore = b->size;
    }
}
#endif

void ___58b20h(unsigned int err_n, ...);

__POINTER__ dRMemory_alloc(size_t size){

    __POINTER__          alloc;
    __DWORD__           alloc_dos, n;
    AllocEntry *    ptr;

    ptr = (AllocEntry *)___24ccb0h.linear;

    n = 0;
    while(ptr[n].type&&(n < (MEM_REGISTRY_SIZE/sizeof(AllocEntry)))) n++;

    if(n == (MEM_REGISTRY_SIZE/sizeof(AllocEntry))) ___58b20h(0xd);

    if(size >= 0x100000){

        size |= 0xfff;
        size++;
    }

#if defined(DR_CONSOLE)
	/* N64: se la memoria finisce fermarsi, non restituire un blocco vecchio */
	alloc = size >= MINIMO ? dr_zona_alloc(size) : 0;
	if(!alloc && !(alloc = malloc(size))){
		void dr_dump(const char *, unsigned int);
		static char msg[48];
		snprintf(msg, sizeof(msg), "Memoria finita: servivano %u byte", (unsigned)size);
		dr_dump(msg, 0);
	}
	else {
#else
	if((alloc = malloc(size)) != (__POINTER__)0){
#endif

        ptr[n].linear = alloc;
        ptr[n].nbytes = size;
        ptr[n].type = DOS4G_MEMORY;
    }

    return ptr[n].linear;
}

void dRMemory_free(__POINTER__ mem){

    __DWORD__           n;
    AllocEntry *    ptr;

    ptr = (AllocEntry *)___24ccb0h.linear;

    n = 0;
    while((n < (MEM_REGISTRY_SIZE/sizeof(AllocEntry)))&&(mem != ptr[n].linear)) n++;

    if(n == (MEM_REGISTRY_SIZE/sizeof(AllocEntry))) ___58b20h(0xe);

    switch(ptr[n].type){
    case NO_MEMORY:
        ___58b20h(0xe);
        break;
    case DOS4G_MEMORY:
#if defined(DR_CONSOLE)
        if(!dr_zona_free(ptr[n].linear))
#endif
        free(ptr[n].linear);
        break;
    default:
        break;
    }

    ptr[n].type = NO_MEMORY;
}

__POINTER__ dRMemory_resize(__POINTER__ mem, size_t size){
/*
    __DWORD__           n;
    AllocEntry *    ptr;
    __POINTER__          new_mem;

    ptr = ___24ccb0h.linear;

    n = 0;
    while((mem != ptr[n].linear)&&(n < (MEM_REGISTRY_SIZE/sizeof(AllocEntry)))) n++;

    if(n == (MEM_REGISTRY_SIZE/sizeof(AllocEntry))) ___58b20h(0xf);

    switch(ptr[n].type){
    case NO_MEMORY:
        ___58b20h(0xf);
        break;
    case DOS4G_MEMORY:
        new_mem = realloc(ptr[n].linear, size);
        if(new_mem == 0) ___58b20h(0xf);
        ptr[n].linear = new_mem;
        break;
    default:
        break;
    }

    ptr[n].nbytes = size;

    return ptr[n].linear;
*/

    return mem;
}

void dRally_Memory_init(void){

    __POINTER__  alloc;
    size_t  size = MEM_REGISTRY_SIZE;

    if(size >= 0x100000){
    
        size |= 0xfff;
        size++;
    }

    alloc = malloc(size);

    if(alloc == 0) ___58b20h(4);
    
    ___24ccb0h.linear = alloc;
    ___24ccb0h.nbytes = size;

    memset(___24ccb0h.linear, 0, size);
#if defined(DR_CONSOLE)
    zona_init();
#endif
}

void dRally_Memory_clean(void){

    __DWORD__           n;
    AllocEntry *    ptr;


    if((ptr = (AllocEntry *)___24ccb0h.linear) != (AllocEntry *)0){    

        n = 0;
        while(n < (MEM_REGISTRY_SIZE/sizeof(AllocEntry))){

            if(ptr[n].type != NO_MEMORY) dRMemory_free(ptr[n].linear);
            n++;
        }

        free(___24ccb0h.linear);
        memset(&___24ccb0h, 0, sizeof(AllocBase));
    }
}
