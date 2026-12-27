/* fopen del gioco: lettura da DragonFS, scrittura in RAM (persa allo spegnimento). */
#include <libdragon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

FILE *__real_fopen(const char *name, const char *mode);
int __real_fclose(FILE *f);

#define NFILES 16
#define CAP (64*1024)
static struct { char name[64]; char *data; size_t len; FILE *open; int writing; } ram[NFILES];

static int find(const char *name){
    for(int i=0;i<NFILES;i++) if(ram[i].data && !strcmp(ram[i].name, name)) return i;
    return -1;
}

FILE *__wrap_fopen(const char *name, const char *mode){
    if(strchr(name, ':')) return __real_fopen(name, mode);
    while(name[0]=='.' && (name[1]=='/' || name[1]=='\\')) name += 2;
    int i = find(name);
    if(mode[0]=='w'){
        for(int k=0; i<0 && k<NFILES; k++) if(!ram[k].data) i = k;
        if(i<0 || strlen(name) >= sizeof(ram[0].name)){ errno = ENOSPC; return NULL; }
        if(!ram[i].data){ ram[i].data = malloc(CAP); strcpy(ram[i].name, name); }
        ram[i].len = 0; ram[i].writing = 1;
        return ram[i].open = fmemopen(ram[i].data, CAP, "w+");
    }
    if(i>=0){
        ram[i].writing = 0;
        return ram[i].open = fmemopen(ram[i].data, ram[i].len ? ram[i].len : 1, "r");
    }
    char path[96];
    snprintf(path, sizeof(path), "rom:/%s", name);
    for(char *p = path; *p; p++) if(*p=='\\') *p = '/';
    return __real_fopen(path, mode);
}

int __wrap_fclose(FILE *f){
    for(int i=0;i<NFILES;i++) if(ram[i].open == f){
        if(ram[i].writing){ fseek(f, 0, SEEK_END); long n = ftell(f); ram[i].len = n>0 ? n : 0; }
        ram[i].open = NULL;
        break;
    }
    return __real_fclose(f);
}
