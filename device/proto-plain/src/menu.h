/* Where you are in the menu. No drawing and no writing: the menu only reads. */
#ifndef MENU_H
#define MENU_H
#include "plain.h"

typedef enum { V_HOME, V_RING, V_TODAY, V_LIST, V_RECORD, V_LOG, V_FIX } view;
typedef enum { I_TODAY, I_LIST, I_LOG, I_LOCK, I_FACE, I_SET, I_BACK, I_COUNT } item;
typedef enum { F_DONE, F_OPEN, F_COUNT } filter; /* two dots, never "all" */

#define LIST_ROWS 3
#define LOG_PAGES 6 /* owner, room, then in, is, may, to */

typedef struct {
    view v;
    int item, filter;
    int cursor; /* list: 0 is the filter at the top, then rows from newest */
    int page;
} menu;

/* rows = records passing the filter. Returns 1 to lock the screen, 2 to open the
 * face choices, 3 the settings. */
int menu_press(menu *m, plain_event ev, int rows);
void menu_home(menu *m);
#endif
