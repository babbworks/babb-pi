#include "name.h"

static void erase(name_entry *n) { if (n->len) n->text[--n->len] = 0; }

/* B moves one cell, hold B a row; A takes; hold A deletes; both ends it. */
void name_press(name_entry *n, plain_event ev) {
    if (ev == EV_B) n->at = (n->at + 1) % NAME_CELLS;
    else if (ev == EV_HOLD_B) n->at = (n->at + NAME_COLS) % NAME_CELLS;
    else if (ev == EV_HOLD_A) erase(n);
    else if (ev == EV_BOTH) n->done = n->len > 0;
    else if (ev == EV_A) {
        if (n->at == NAME_DEL) erase(n);
        else if (n->at == NAME_DONE) n->done = n->len > 0;
        else if (n->len < NAME_MAX_LEN) {
            n->text[n->len++] = (char)('A' + n->at);
            n->text[n->len] = 0;
            if (n->len == NAME_MAX_LEN) n->at = NAME_DONE;
        }
    }
}
