/* Choosing a name from 26 letters, delete and a tick, with two buttons. */
#ifndef NAME_H
#define NAME_H
#include "logbook.h"

#define NAME_COLS 7
#define NAME_CELLS 28 /* A..Z, then delete, then tick */
#define NAME_DEL 26
#define NAME_DONE 27

typedef struct { char text[NAME_MAX_LEN + 1]; int len, at, done; } name_entry;

void name_press(name_entry *n, plain_event ev);
#endif
