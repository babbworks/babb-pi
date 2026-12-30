#include "menu.h"
#include <string.h>

void menu_home(menu *m) { memset(m, 0, sizeof *m); }

/* Both: in from the dots, straight out from anywhere. Holding one: a step back. */
int menu_press(menu *m, plain_event ev, int rows) {
    if (ev == EV_BOTH) {
        if (m->v == V_HOME) m->v = V_RING;
        else menu_home(m);
        return 0;
    }
    if (ev == EV_HOLD_A || ev == EV_HOLD_B) {
        if (m->v == V_RECORD) m->v = V_LIST;
        else if (m->v == V_RING) menu_home(m);
        else if (m->v != V_HOME) m->v = V_RING;
        return 0;
    }
    if (ev != EV_A && ev != EV_B) return 0;
    switch (m->v) {
    case V_RING:
        if (ev == EV_B) m->item = (m->item + 1) % I_COUNT;
        else if (m->item == I_TODAY) m->v = V_TODAY;
        else if (m->item == I_LIST) { m->v = V_LIST; m->cursor = 0; m->filter = F_DONE; }
        else if (m->item == I_LOG) { m->v = V_LOG; m->page = 0; }
        else if (m->item == I_LOCK) { menu_home(m); return 1; }
        else if (m->item == I_FACE) { menu_home(m); return 2; }
        else if (m->item == I_SET) { menu_home(m); return 3; }
        else menu_home(m);
        break;
    case V_TODAY:
        if (ev == EV_A) m->v = V_RING;
        else { m->v = V_LIST; m->item = I_LIST; m->cursor = 0; m->filter = F_DONE; }
        break;
    case V_LIST:
        if (ev == EV_B) m->cursor = (m->cursor + 1) % (rows + 1);
        else if (m->cursor == 0) m->filter = (m->filter + 1) % F_COUNT;
        else m->v = V_RECORD;
        break;
    case V_RECORD:
        if (ev == EV_A) m->v = V_FIX; /* the flow itself is fix.c's */
        else { m->cursor = m->cursor % rows + 1; }
        break;
    case V_LOG:
        if (ev == EV_A) m->v = V_RING;
        else m->page = (m->page + 1) % LOG_PAGES;
        break;
    default: break;
    }
    return 0;
}
