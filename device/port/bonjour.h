/* Bonjour presence (design + host-proved state machine).
 *
 * Mechanism chosen: BLE advertisements + GATT ask/grant, because
 * ESP32-S3 has BLE 5 and presence must cost little power and
 * share nothing while looking. Advertisement carries ONLY a
 * code, a place word, and offered services -- never a name,
 * never identity, never log contents (codes-only opsec, D-36;
 * names not forbidden but never broadcast by default).
 *
 * Honest boundary: this module is the protocol/state layer.
 * The BLE radio driver is NOT in this build (firmware stub
 * behind BABB_BLE, default off); peers arrive only through
 * bonjour_seen() callbacks a radio driver will call. No peer
 * is ever invented. Silence is never yes: a grant exists only
 * after an explicit human pick on the asked device, scoped
 * (service + minutes), and it ends by expiry or revocation.
 *
 * Payload (31-byte BLE adv budget, manufacturer data):
 *  [0..1] 'B','J' magic   [2] version=1   [3] offers bitmask
 *  [4..10] code, NUL-padded (7)  [11..18] place word (8)
 *  [19] flags: bit0 asks-open    rest zero/reserved
 */
#ifndef BONJOUR_H
#define BONJOUR_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
#include <stddef.h>
#define BONJOUR_OFFER_CLOCK 1
#define BONJOUR_OFFER_LOG   2
#define BONJOUR_OFFER_HELLO 4
#define BONJOUR_MAX_PEERS 8
#define BONJOUR_PAYLOAD_LEN 20
typedef enum { BJ_IDLE=0, BJ_LOOKING, BJ_ASKING, BJ_WAITING,
               BJ_ASKED, BJ_GRANTED, BJ_DENIED } bonjour_state;
typedef struct {
    char code[8]; char place[9]; uint8_t offers;
    uint64_t last_seen_tick; int used;
} bonjour_peer;
typedef struct {
    bonjour_state state;
    bonjour_peer peers[BONJOUR_MAX_PEERS];
    int selected;            /* peer index or -1 */
    uint8_t ask_offer;       /* service asked for */
    uint16_t grant_min;      /* scope: minutes granted */
    uint64_t grant_until;    /* monotonic tick grant ends */
    char my_code[8]; char my_place[9]; uint8_t my_offers;
} bonjour;
void bonjour_init(bonjour*b,const char*my_code,const char*my_place,
                  uint8_t my_offers);
/* Encode/decode advertisement payload. Decode rejects bad
 * magic/version; returns 0 ok. */
unsigned bonjour_encode(const bonjour*b,uint8_t*buf,unsigned cap);
int bonjour_decode(const uint8_t*buf,unsigned len,bonjour_peer*out);
/* Radio callbacks (future BLE driver / host tests). */
void bonjour_look(bonjour*b);                 /* start listening */
void bonjour_stop(bonjour*b);
int  bonjour_seen(bonjour*b,const bonjour_peer*p,uint64_t now);
int  bonjour_ask(bonjour*b,int peer,uint8_t offer); /* -> WAITING */
void bonjour_ask_result(bonjour*b,int granted,uint16_t grant_min,
                        uint64_t now);
void bonjour_incoming_ask(bonjour*b,int peer,uint8_t offer);
int  bonjour_answer(bonjour*b,int grant,uint16_t grant_min,uint64_t now);
int  bonjour_tick(bonjour*b,uint64_t now); /* expiry; 1 if changed */
#ifdef __cplusplus
}
#endif
#endif
