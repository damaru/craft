#ifndef SC_SAFEC_POLL_H
#define SC_SAFEC_POLL_H

#include <stddef.h>
#include <stdint.h>

/* Cancellable OS-handle readiness polling (concurrency-io-readiness-and-deadlines). */

#define SC_POLL_IN  1u
#define SC_POLL_OUT 2u
#define SC_POLL_ERR 4u
#define SC_POLL_HUP 8u

typedef struct sc_poll_fd {
    int64_t  handle;
    uint32_t events;
    uint32_t revents;
} sc_poll_fd;

/* Returns the number of descriptors with events, 0 on timeout, or < 0.
   timeout_ms == UINT64_MAX means no deadline. Cancellation returns
   -SC_E_CANCELLED (-18) when the thread binding provides a wake object or
   cancellation slices. */
int sc_poll_wait(sc_poll_fd *fds, size_t nfds, uint64_t timeout_ms);

#endif
