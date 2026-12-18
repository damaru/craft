#ifndef SC_OS_POSIX_NET_INTERNAL_H
#define SC_OS_POSIX_NET_INTERNAL_H

/* Internal helpers shared by the POSIX socket sources.  Only static inline
   helpers live here, so each public function still has its own object file
   and no extra symbol is exported. */

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "internal.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

static inline int net_fail_errno(int e)
{
    errno = e;
    return sc_errmap(e);
}

/* Validate an OS handle and turn it into a descriptor. */
static inline int net_handle_fd(sc_handle_t h, int *fd)
{
    int v = (int)h;

    if (h < 0 || (sc_handle_t)v != h) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (fd != NULL)
        *fd = v;
    return SC_OK;
}

/* Require the socket to have a default peer (UDP connect / accepted stream):
   send and recv without a prior connect are InvalidInput. */
static inline int net_require_peer(int fd)
{
    struct sockaddr_storage ss;
    socklen_t slen = (socklen_t)sizeof ss;

    if (getpeername(fd, (struct sockaddr *)&ss, &slen) == 0)
        return SC_OK;
    if (errno == ENOTCONN || errno == EINVAL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    return sc_errmap(errno);
}

/* Map an sc_sockaddr family to an address family. */
static inline int net_domain(int family, int *domain)
{
    if (family == SC_AF_INET) {
        *domain = AF_INET;
        return SC_OK;
    }
    if (family == SC_AF_INET6) {
        *domain = AF_INET6;
        return SC_OK;
    }
    errno = EINVAL;
    return -SC_E_INVAL;
}

/* Put fd in non-blocking mode and close-on-exec. */
static inline int net_fd_setup(int fd)
{
    int fl = fcntl(fd, F_GETFL, 0);
    int fdfl;

    if (fl < 0)
        return -1;
    if (fcntl(fd, F_SETFL, fl | O_NONBLOCK) < 0)
        return -1;
    fdfl = fcntl(fd, F_GETFD, 0);
    if (fdfl < 0)
        return -1;
    if (fcntl(fd, F_SETFD, fdfl | FD_CLOEXEC) < 0)
        return -1;
    return 0;
}

/* Create a non-blocking close-on-exec socket, or -1 with errno set. */
static inline int net_socket_open(int domain, int type, int protocol)
{
    int fd = socket(domain, type, protocol);
    int e;

    if (fd < 0)
        return -1;
    if (net_fd_setup(fd) != 0) {
        e = errno;
        (void)close(fd);
        errno = e;
        return -1;
    }
#ifdef SO_NOSIGPIPE
    {
        int one = 1;

        (void)setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one,
                         (socklen_t)sizeof one);
    }
#endif
    return fd;
}

/* Create a non-blocking close-on-exec pipe, or -1 with errno set. */
static inline int net_pipe_make(int p[2])
{
    int q[2];
    int e;

    if (pipe(q) != 0)
        return -1;
    if (net_fd_setup(q[0]) != 0 || net_fd_setup(q[1]) != 0) {
        e = errno;
        (void)close(q[0]);
        (void)close(q[1]);
        errno = e;
        return -1;
    }
    p[0] = q[0];
    p[1] = q[1];
    return 0;
}

/* Convert sc_sockaddr to a socket address. */
static inline int net_sa_from_addr(const sc_sockaddr *a,
                                   struct sockaddr_storage *ss,
                                   socklen_t *len)
{
    memset(ss, 0, sizeof *ss);
    if (a->family == SC_AF_INET) {
        struct sockaddr_in *s4 = (struct sockaddr_in *)(void *)ss;

        s4->sin_family = AF_INET;
        s4->sin_port = htons(a->port);
        memcpy(&s4->sin_addr, a->addr, 4);
        *len = (socklen_t)sizeof *s4;
        return SC_OK;
    }
    if (a->family == SC_AF_INET6) {
        struct sockaddr_in6 *s6 = (struct sockaddr_in6 *)(void *)ss;

        s6->sin6_family = AF_INET6;
        s6->sin6_port = htons(a->port);
        s6->sin6_flowinfo = 0;
        memcpy(&s6->sin6_addr, a->addr, 16);
        s6->sin6_scope_id = a->scope;
        *len = (socklen_t)sizeof *s6;
        return SC_OK;
    }
    errno = EINVAL;
    return -SC_E_INVAL;
}

/* Convert a socket address back to sc_sockaddr. */
static inline int net_addr_from_sa(const struct sockaddr *sa, socklen_t len,
                                   sc_sockaddr *a)
{
    memset(a, 0, sizeof *a);
    if (sa->sa_family == AF_INET) {
        const struct sockaddr_in *s4 = (const struct sockaddr_in *)(const void *)sa;

        if (len < (socklen_t)sizeof *s4) {
            errno = EINVAL;
            return -SC_E_INVAL;
        }
        a->family = SC_AF_INET;
        memcpy(a->addr, &s4->sin_addr, 4);
        a->port = ntohs(s4->sin_port);
        a->scope = 0;
        return SC_OK;
    }
    if (sa->sa_family == AF_INET6) {
        const struct sockaddr_in6 *s6 = (const struct sockaddr_in6 *)(const void *)sa;

        if (len < (socklen_t)sizeof *s6) {
            errno = EINVAL;
            return -SC_E_INVAL;
        }
        a->family = SC_AF_INET6;
        memcpy(a->addr, &s6->sin6_addr, 16);
        a->port = ntohs(s6->sin6_port);
        a->scope = (uint32_t)s6->sin6_scope_id;
        return SC_OK;
    }
    errno = EAFNOSUPPORT;
    return -SC_E_UNSUPPORTED;
}

/* IPv6 sockets are v6-only (std/net listener and UDP bind rules). */
static inline int net_set_v6only(int fd)
{
    int one = 1;

    return setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &one,
                      (socklen_t)sizeof one);
}

static inline int net_set_reuseaddr(int fd)
{
    int one = 1;

    return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one,
                      (socklen_t)sizeof one);
}

/* ---- monotonic deadline and cancellable readiness wait ---- */

struct net_deadline {
    int has;
    int immediate;
    int immediate_used;
    uint64_t at;
};

static inline uint64_t net_mono_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static inline void net_deadline_init(struct net_deadline *d,
                                     uint64_t timeout_ms, int has_timeout)
{
    uint64_t now;

    d->has = 0;
    d->immediate = 0;
    d->immediate_used = 0;
    d->at = 0;
    if (!has_timeout)
        return;
    d->has = 1;
    now = net_mono_ms();
    if (timeout_ms == 0) {
        d->immediate = 1;
        d->at = now;
        return;
    }
    if (timeout_ms > UINT64_MAX - now)
        d->at = UINT64_MAX;
    else
        d->at = now + timeout_ms;
}

/* Wait for readiness on fd with cancellation, optional deadline and the task
   budget.  A timeout of zero polls once and never blocks.  Returns SC_OK,
   -SC_E_TIMEDOUT, -SC_E_CANCELLED or another mapped error. */
static inline int net_wait_ready(struct sc_wake *w, int fd, short events,
                                 struct net_deadline *d, int cancellable,
                                 short *revents)
{
    if (revents != NULL)
        *revents = 0;

    if (d != NULL && d->has && d->immediate) {
        struct pollfd pfd;
        int pr;

        if (d->immediate_used)
            return -SC_E_TIMEDOUT;
        d->immediate_used = 1;
        if (cancellable && sc_task_cancelled())
            return -SC_E_CANCELLED;
        pfd.fd = fd;
        pfd.events = events;
        pfd.revents = 0;
        for (;;) {
            pr = poll(&pfd, 1, 0);
            if (pr < 0 && errno == EINTR)
                continue;
            break;
        }
        if (pr < 0)
            return sc_errmap(errno);
        if (pr == 0)
            return -SC_E_TIMEDOUT;
        if (revents != NULL)
            *revents = pfd.revents;
        return SC_OK;
    }

    for (;;) {
        int has_slice = 0;
        uint64_t slice = 0;
        short rev = 0;
        int r;

        if (d != NULL && d->has) {
            uint64_t now = net_mono_ms();

            if (now >= d->at)
                return -SC_E_TIMEDOUT;
            slice = d->at - now;
            has_slice = 1;
        }
        r = sc_wake_wait(w, fd, events, slice, has_slice, cancellable, &rev);
        if (r == SC_OK) {
            if (revents != NULL)
                *revents = rev;
            return SC_OK;
        }
        if (r == -SC_E_TIMEDOUT) {
            if (d != NULL && d->has) {
                if (net_mono_ms() >= d->at)
                    return -SC_E_TIMEDOUT;
                if (cancellable)
                    return -SC_E_CANCELLED; /* budget expiry */
                continue;
            }
            if (cancellable)
                return -SC_E_CANCELLED; /* budget expiry */
            return -SC_E_TIMEDOUT;
        }
        return r;
    }
}

static inline int net_send_flags(void)
{
    return MSG_NOSIGNAL;
}

#endif
