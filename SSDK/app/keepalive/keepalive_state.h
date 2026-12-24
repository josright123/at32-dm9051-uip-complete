/*
 * keepalive_state.h
 * ----------------
 * This header defines a lightweight state‑machine used by the keep‑alive
 * implementation to track the lifecycle of a pending TCP close operation.
 *
 * The original code stored close‑related flags directly in
 * `struct bridge_conn_state` (fields `newdata_cp` and `close_pending`).
 * By introducing `keepalive_close_state_t` we obtain a clear, self‑contained
 * representation of the close process without altering the existing public
 * API.
 *
 * The state machine has four states:
 *   CLOSE_IDLE      – No close operation pending.
 *   CLOSE_WAIT_ACK  – FIN sent, waiting for ACK.
 *   CLOSE_FIN_SENT  – FIN already sent, may need retry.
 *   CLOSE_DONE      – Close handshake finished.
 *
 * An array `close_state[UIP_CONNS]` holds the current state for each
 * possible uIP connection. It is declared `static` so that each translation
 * unit that includes this header gets its own private copy; the keep‑alive
 * core (`uip_keepalive_code.c`) and the close‑handling module
 * (`uip_keepalive_uip_close.c`) both include the header and therefore share
 * the same definition.
 */

#ifndef KEEPALIVE_STATE_H
#define KEEPALIVE_STATE_H
#if CLOSE_STATE_STUDY
#include "uip.h"   /* for UIP_CONNS definition */

/**
 * keepalive_close_state_t – simple state machine for a pending close.
 */
typedef enum {
    CLOSE_IDLE,      /* No closing activity */
    CLOSE_WAIT_ACK,  /* FIN sent, waiting for ACK */
    CLOSE_FIN_SENT,  /* FIN already sent, may need retry */
    CLOSE_DONE       /* Close handshake completed */
} keepalive_close_state_t;

/**
 * Per‑connection close state array.
 */
extern keepalive_close_state_t close_state[UIP_CONNS];
#endif
#endif /* KEEPALIVE_STATE_H */
