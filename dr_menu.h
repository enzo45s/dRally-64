/* Voci di menu che su console non hanno senso: si nascondono senza rinumerare,
 * perche' il codice riconosce le voci dalla posizione. */
#ifndef DR_MENU_H
#define DR_MENU_H
static inline int dr_menu_hidden(int menu, int row){
#if defined(DR_CONSOLE)
    if(menu == 0) return row == 1 || row == 6;      /* Multiplayer, Exit To DOS */
    if(menu == 3) return row == 4;                  /* gamepad PC; 2 e 3 sono Screen Size e Controls */
#endif
    (void)menu; (void)row;
    return 0;
}
/* quante voci nascoste prima di 'row' */
static inline int dr_menu_skipped(int menu, int row){
    int n = 0;
    for(int i = 0; i < row; i++) n += dr_menu_hidden(menu, i);
    return n;
}
#endif
