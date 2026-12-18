#include "net_internal.h"

#if defined(SC_THREAD_PARALLEL) && SC_THREAD_PARALLEL
#include <pthread.h>
#endif

#define NET_HOST_MAX 253u
#define NET_RESOLVE_SLOTS 4

static int net_gai_status(int rc)
{
    switch (rc) {
    case 0:
        return SC_OK;
#if defined(EAI_NONAME)
    case EAI_NONAME:
        return SC_NET_NOHOST;
#endif
#if defined(EAI_NODATA) && (!defined(EAI_NONAME) || EAI_NODATA != EAI_NONAME)
    case EAI_NODATA:
        return SC_NET_NOHOST;
#endif
#if defined(EAI_AGAIN)
    case EAI_AGAIN:
        return SC_NET_AGAIN;
#endif
    default:
        return SC_NET_FAIL;
    }
}

/* Resolve host into a binding-owned array of addresses. */
static int net_resolve_core(const char *host, uint16_t port,
                            sc_sockaddr **out, size_t *out_count)
{
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    struct addrinfo *ai;
    sc_sockaddr *arr = NULL;
    size_t n = 0;
    size_t cap = 0;
    int rc;

    *out = NULL;
    *out_count = 0;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = 0;
    hints.ai_protocol = 0;
    hints.ai_flags = 0;
    rc = getaddrinfo(host, NULL, &hints, &res);
    if (rc != 0)
        return net_gai_status(rc);
    for (ai = res; ai != NULL; ai = ai->ai_next) {
        sc_sockaddr sa;
        size_t i;
        int dup = 0;
        int st;

        if (ai->ai_family != AF_INET && ai->ai_family != AF_INET6)
            continue;
        if (ai->ai_socktype != SOCK_STREAM && ai->ai_socktype != SOCK_DGRAM)
            continue;
        if (ai->ai_addr == NULL)
            continue;
        st = net_addr_from_sa(ai->ai_addr, ai->ai_addrlen, &sa);
        if (st != SC_OK)
            continue;
        sa.port = port;
        for (i = 0; i < n; i++) {
            if (arr[i].family == sa.family && arr[i].scope == sa.scope &&
                memcmp(arr[i].addr, sa.addr, 16) == 0) {
                dup = 1;
                break;
            }
        }
        if (dup)
            continue;
        if (n == cap) {
            size_t nc = cap ? cap * 2u : 8u;
            sc_sockaddr *na;

            if (nc > SIZE_MAX / sizeof *na) {
                free(arr);
                freeaddrinfo(res);
                return SC_NET_FAIL;
            }
            na = (sc_sockaddr *)realloc(arr, nc * sizeof *na);
            if (na == NULL) {
                free(arr);
                freeaddrinfo(res);
                return SC_NET_FAIL;
            }
            arr = na;
            cap = nc;
        }
        arr[n++] = sa;
    }
    freeaddrinfo(res);
    if (n == 0) {
        free(arr);
        return SC_NET_FAIL;
    }
    *out = arr;
    *out_count = n;
    return SC_OK;
}

static int net_resolve_validate(const uint8_t *host, size_t n, char *hostbuf)
{
    if (host == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    if (n == 0 || n > NET_HOST_MAX || memchr(host, 0, n) != NULL)
        return SC_NET_NOHOST;
    memcpy(hostbuf, host, n);
    hostbuf[n] = '\0';
    return SC_OK;
}

static void net_resolve_emit(const sc_sockaddr *arr, size_t cnt,
                             sc_sockaddr *out, size_t cap, size_t *count)
{
    if (out != NULL && cap > 0 && cnt > 0) {
        size_t m = cnt < cap ? cnt : cap;

        memcpy(out, arr, m * sizeof *out);
    }
    *count = cnt;
}

#if defined(SC_THREAD_PARALLEL) && SC_THREAD_PARALLEL

struct net_res_job {
    pthread_mutex_t mu;
    int refs;
    int status;
    sc_sockaddr *addrs;
    size_t count;
    int done_r;
    int done_w;
    char host[NET_HOST_MAX + 1];
    uint16_t port;
};

static pthread_mutex_t net_slot_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_once_t net_slot_once = PTHREAD_ONCE_INIT;
static int net_slot_used;
static int net_slot_pipe[2] = { -1, -1 };

static void net_slot_pipe_init(void)
{
    int p[2];

    if (net_pipe_make(p) == 0) {
        net_slot_pipe[0] = p[0];
        net_slot_pipe[1] = p[1];
    }
}

static int net_slot_acquire(struct sc_wake *w)
{
    pthread_once(&net_slot_once, net_slot_pipe_init);
    for (;;) {
        if (sc_task_cancelled())
            return -SC_E_CANCELLED;
        pthread_mutex_lock(&net_slot_mu);
        if (net_slot_used < NET_RESOLVE_SLOTS) {
            net_slot_used++;
            pthread_mutex_unlock(&net_slot_mu);
            return SC_OK;
        }
        pthread_mutex_unlock(&net_slot_mu);
        if (net_slot_pipe[0] >= 0) {
            struct pollfd pfd;
            size_t ready = 0;
            int r;

            pfd.fd = net_slot_pipe[0];
            pfd.events = POLLIN;
            pfd.revents = 0;
            r = sc_wake_poll(w, &pfd, 1, 0, 0, 1, &ready);
            if (r == -SC_E_CANCELLED || r == -SC_E_TIMEDOUT)
                return -SC_E_CANCELLED;
            if (r != SC_OK)
                return r;
            if ((pfd.revents & POLLIN) != 0) {
                char b;
                ssize_t rr = read(net_slot_pipe[0], &b, 1);

                (void)rr;
            }
        } else {
            size_t ready = 0;
            int r;

            r = sc_wake_poll(w, NULL, 0, (uint64_t)SC_OS_POLL_INTERVAL_MS,
                             1, 1, &ready);
            if (r == -SC_E_CANCELLED)
                return -SC_E_CANCELLED;
            if (r == -SC_E_TIMEDOUT) {
                if (sc_task_budget_ms() == 0)
                    return -SC_E_CANCELLED;
                continue;
            }
            if (r != SC_OK)
                return r;
        }
    }
}

static void net_slot_release(void)
{
    pthread_mutex_lock(&net_slot_mu);
    if (net_slot_used > 0)
        net_slot_used--;
    pthread_mutex_unlock(&net_slot_mu);
    if (net_slot_pipe[1] >= 0) {
        char b = 1;
        ssize_t rr;

        do {
            rr = write(net_slot_pipe[1], &b, 1);
        } while (rr < 0 && errno == EINTR);
        (void)rr;
    }
}

static void net_job_unref(struct net_res_job *j)
{
    int last;

    pthread_mutex_lock(&j->mu);
    last = (--j->refs == 0);
    pthread_mutex_unlock(&j->mu);
    if (!last)
        return;
    free(j->addrs);
    if (j->done_r >= 0)
        (void)close(j->done_r);
    if (j->done_w >= 0)
        (void)close(j->done_w);
    pthread_mutex_destroy(&j->mu);
    free(j);
}

static void *net_job_worker(void *arg)
{
    struct net_res_job *j = (struct net_res_job *)arg;
    sc_sockaddr *arr = NULL;
    size_t cnt = 0;
    char b = 1;
    ssize_t rr;
    int st = net_resolve_core(j->host, j->port, &arr, &cnt);

    j->status = st;
    if (st == SC_OK) {
        j->addrs = arr;
        j->count = cnt;
    } else {
        free(arr);
        j->addrs = NULL;
        j->count = 0;
    }
    do {
        rr = write(j->done_w, &b, 1);
    } while (rr < 0 && errno == EINTR);
    (void)rr;
    net_slot_release();
    net_job_unref(j);
    return NULL;
}

int sc_net_resolve(const uint8_t *host, size_t n, uint16_t port,
                   sc_sockaddr *out, size_t cap, size_t *count)
{
    struct net_res_job *j;
    struct sc_wake *w;
    pthread_t th;
    char hostbuf[NET_HOST_MAX + 1];
    int saved = errno;
    int rc;
    int st;
    int p[2];

    if (count == NULL || (out == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *count = 0;
    rc = net_resolve_validate(host, n, hostbuf);
    if (rc != SC_OK)
        return rc;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;

    w = sc_wake_get();
    st = net_slot_acquire(w);
    if (st != SC_OK)
        return st;

    j = (struct net_res_job *)calloc(1, sizeof *j);
    if (j == NULL) {
        net_slot_release();
        return SC_NET_FAIL;
    }
    j->done_r = -1;
    j->done_w = -1;
    if (pthread_mutex_init(&j->mu, NULL) != 0) {
        free(j);
        net_slot_release();
        return SC_NET_FAIL;
    }
    j->refs = 1;
    memcpy(j->host, hostbuf, n + 1);
    j->port = port;
    if (net_pipe_make(p) != 0) {
        pthread_mutex_destroy(&j->mu);
        free(j);
        net_slot_release();
        return SC_NET_FAIL;
    }
    j->done_r = p[0];
    j->done_w = p[1];
    j->refs = 2;
    if (pthread_create(&th, NULL, net_job_worker, j) != 0) {
        j->refs = 1;
        net_job_unref(j);
        net_slot_release();
        return SC_NET_FAIL;
    }
    (void)pthread_detach(th);

    for (;;) {
        struct pollfd pfd;
        size_t ready = 0;
        int r;

        pfd.fd = j->done_r;
        pfd.events = POLLIN;
        pfd.revents = 0;
        r = sc_wake_poll(w, &pfd, 1, 0, 0, 1, &ready);
        if (r == -SC_E_CANCELLED || r == -SC_E_TIMEDOUT) {
            net_job_unref(j);
            return -SC_E_CANCELLED;
        }
        if (r != SC_OK) {
            net_job_unref(j);
            return SC_NET_FAIL;
        }
        if ((pfd.revents & (POLLIN | POLLHUP)) != 0) {
            char b;
            ssize_t rr;

            do {
                rr = read(j->done_r, &b, 1);
            } while (rr < 0 && errno == EINTR);
            (void)rr;
            break;
        }
    }
    st = j->status;
    if (st == SC_OK) {
        net_resolve_emit(j->addrs, j->count, out, cap, count);
        errno = saved;
    } else {
        *count = 0;
    }
    net_job_unref(j);
    return st;
}

#else

int sc_net_resolve(const uint8_t *host, size_t n, uint16_t port,
                   sc_sockaddr *out, size_t cap, size_t *count)
{
    sc_sockaddr *arr = NULL;
    size_t cnt = 0;
    char hostbuf[NET_HOST_MAX + 1];
    int saved = errno;
    int rc;
    int st;

    if (count == NULL || (out == NULL && cap > 0)) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *count = 0;
    rc = net_resolve_validate(host, n, hostbuf);
    if (rc != SC_OK)
        return rc;

    st = net_resolve_core(hostbuf, port, &arr, &cnt);
    if (st != SC_OK)
        return st;
    net_resolve_emit(arr, cnt, out, cap, count);
    free(arr);
    errno = saved;
    return SC_OK;
}

#endif
