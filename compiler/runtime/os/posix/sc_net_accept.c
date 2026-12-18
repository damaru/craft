#include "net_internal.h"

int sc_net_accept(sc_handle_t h, uint64_t timeout_ms, int has_timeout,
                  sc_handle_t *out, sc_sockaddr *peer)
{
    struct net_deadline dl;
    struct sc_wake *w;
    int saved = errno;
    int lfd;
    int rc;

    if (out == NULL) {
        errno = EINVAL;
        return -SC_E_INVAL;
    }
    *out = SC_OS_BAD_HANDLE;
    if (peer != NULL)
        memset(peer, 0, sizeof *peer);
    rc = net_handle_fd(h, &lfd);
    if (rc != SC_OK)
        return rc;
    if (sc_task_cancelled())
        return -SC_E_CANCELLED;

    net_deadline_init(&dl, timeout_ms, has_timeout);
    w = sc_wake_get();
    for (;;) {
        struct sockaddr_storage ss;
        socklen_t slen = (socklen_t)sizeof ss;
        short rev = 0;
        int cfd;
        int e;

        if (peer != NULL)
            cfd = accept(lfd, (struct sockaddr *)&ss, &slen);
        else
            cfd = accept(lfd, NULL, NULL);
        if (cfd >= 0) {
            if (net_fd_setup(cfd) != 0) {
                e = errno;
                (void)close(cfd);
                return net_fail_errno(e);
            }
            if (peer != NULL) {
                rc = net_addr_from_sa((const struct sockaddr *)&ss, slen, peer);
                if (rc != SC_OK) {
                    (void)close(cfd);
                    return rc;
                }
            }
            *out = SC_OS_HANDLE(cfd);
            errno = saved;
            return SC_OK;
        }
        e = errno;
        if (e == EINTR)
            continue;
        if (e == EAGAIN || e == EWOULDBLOCK) {
            rc = net_wait_ready(w, lfd, POLLIN, &dl, 1, &rev);
            if (rc != SC_OK)
                return rc;
            continue;
        }
        return net_fail_errno(e);
    }
}
