/* The stamp of an entry: its gen-spec-2 verb, and two header bytes shown as two
 * Braille cells with nothing remapped (dot n is bit n-1, as STREAM's Braille view). Byte 1
 * is the position. Byte 2 is phase (bits 7-6), estimate (5), the roles s o k m
 * (4-1) and even parity (0): v0.1c 2.5 with v0.1d beta-one 4.1. It follows
 * tool/materialize.py, which says what each entry becomes. */
#ifndef STAMP_H
#define STAMP_H
#include "logbook.h"

typedef struct { const char *verb; uint8_t b1, b2; } stamp_t;

/* The stamps for what was just written, from entry `from` on: the statement,
 * if one was made, then the act. Returns how many (0, 1 or 2). */
int stamp_of(const logbook *l, size_t from, stamp_t out[2]);
#endif
