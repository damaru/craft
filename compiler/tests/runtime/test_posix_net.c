/* Runtime tests for the posix network functions: loopback TCP and UDP,
   accept and I/O timeouts, address inspection, and localhost resolution
   (spec/lib/net.md §6, §9; spec/bindings.md §3.7). */

#include "rt.h"
#include "craft_os.h"

static sc_sockaddr loopback_v4(uint16_t port)
{
    sc_sockaddr a;

    memset(&a, 0, sizeof a);
    a.family = SC_AF_INET;
    a.addr[0] = 127;
    a.addr[1] = 0;
    a.addr[2] = 0;
    a.addr[3] = 1;
    a.port = port;
    return a;
}

static int is_loopback_v4(const sc_sockaddr *a)
{
    return a->family == SC_AF_INET && a->addr[0] == 127 &&
           a->addr[1] == 0 && a->addr[2] == 0 && a->addr[3] == 1;
}

static int is_loopback_v6(const sc_sockaddr *a)
{
    size_t i;

    if (a->family != SC_AF_INET6)
        return 0;
    for (i = 0; i < 15; i++) {
        if (a->addr[i] != 0)
            return 0;
    }
    return a->addr[15] == 1;
}

static uint64_t mono_ms(void)
{
    uint64_t secs = 0;
    uint32_t nanos = 0;

    if (sc_time_mono(&secs, &nanos) != SC_OK)
        return 0;
    return secs * 1000u + (uint64_t)(nanos / 1000000u);
}

static int send_all(sc_handle_t h, const void *buf, size_t n)
{
    const unsigned char *p = (const unsigned char *)buf;
    size_t off = 0;

    while (off < n) {
        size_t sent = 0;
        int rc = sc_net_send(h, p + off, n - off, 1000, 1, &sent);

        if (rc != SC_OK)
            return rc;
        if (sent == 0)
            return -SC_E_OTHER;
        off += sent;
    }
    return SC_OK;
}

static int recv_all(sc_handle_t h, void *buf, size_t n)
{
    unsigned char *p = (unsigned char *)buf;
    size_t off = 0;

    while (off < n) {
        size_t got = 0;
        int rc = sc_net_recv(h, p + off, n - off, 1000, 1, &got);

        if (rc != SC_OK)
            return rc;
        if (got == 0)
            return -SC_E_PIPE;
        off += got;
    }
    return SC_OK;
}

static void test_net_resolve(void)
{
    static const uint8_t host[] = "localhost";
    static const uint8_t empty[] = "";
    static const uint8_t nul_host[] = { 'l', 0, 'x' };
    uint8_t long_host[254];
    sc_sockaddr out[8];
    sc_sockaddr one;
    size_t count = 0;
    size_t count2 = 0;
    size_t n;
    size_t i;
    int saw_loop = 0;
    int rc;

    memset(long_host, 'a', sizeof long_host);

    rc = sc_net_resolve(host, sizeof host - 1u, 4321, NULL, 0, &count);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK(count >= 1u);
    if (rc != SC_OK)
        return;

    rc = sc_net_resolve(host, sizeof host - 1u, 4321, out, 8, &count2);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(count2, count);
    n = count < 8u ? count : 8u;
    for (i = 0; i < n; i++) {
        CHECK_EQ_U64(out[i].port, 4321);
        if (is_loopback_v4(&out[i]) || is_loopback_v6(&out[i]))
            saw_loop = 1;
        CHECK(out[i].family == SC_AF_INET || out[i].family == SC_AF_INET6);
    }
    CHECK(saw_loop);

    rc = sc_net_resolve(host, sizeof host - 1u, 80, &one, 1, &count2);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(count2, count);
    CHECK_EQ_U64(one.port, 80);
    CHECK(is_loopback_v4(&one) || is_loopback_v6(&one));

    CHECK_EQ_INT(sc_net_resolve(host, sizeof host - 1u, 80, out, 8, NULL),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_resolve(NULL, 1, 80, out, 8, &count), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_resolve(empty, 0, 80, out, 8, &count), SC_NET_NOHOST);
    CHECK_EQ_INT(sc_net_resolve(nul_host, sizeof nul_host, 80, out, 8,
                                &count), SC_NET_NOHOST);
    CHECK_EQ_INT(sc_net_resolve(long_host, sizeof long_host, 80, out, 8,
                                &count), SC_NET_NOHOST);
}

static void test_tcp_loopback(void)
{
    static const char msg[] = "craft tcp loopback";
    static const char reply[] = "ok";
    sc_sockaddr addr = loopback_v4(0);
    sc_sockaddr bound;
    sc_sockaddr sn;
    sc_sockaddr peer;
    sc_sockaddr cl_local;
    sc_sockaddr peer2;
    sc_handle_t lh = (sc_handle_t)-1;
    sc_handle_t cl = (sc_handle_t)-1;
    sc_handle_t srv = (sc_handle_t)-1;
    sc_handle_t extra = (sc_handle_t)-1;
    char got[64];
    char rbuf[8];
    unsigned char b = 0;
    size_t gotn = 0;
    uint64_t before;
    uint64_t elapsed;
    int rc;

    rc = sc_net_listen(&addr, 8, &lh, &bound);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    CHECK(is_loopback_v4(&bound));
    CHECK(bound.port != 0);

    rc = sc_net_sockname(lh, &sn);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_INT(sn.family, bound.family);
    CHECK_EQ_U64(sn.port, bound.port);
    CHECK_EQ_MEM(sn.addr, bound.addr, 4);

    rc = sc_net_accept(lh, 0, 1, &srv, &peer);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK_EQ_INT(srv, (sc_handle_t)-1);

    before = mono_ms();
    rc = sc_net_accept(lh, 25, 1, &srv, &peer);
    elapsed = mono_ms() - before;
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK(elapsed >= 10u);
    CHECK(elapsed < 10000u);

    rc = sc_net_connect(&bound, 1000, 1, &cl);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        goto cleanup;

    rc = sc_net_sockname(cl, &cl_local);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK(is_loopback_v4(&cl_local));
    CHECK(cl_local.port != 0);

    rc = sc_net_peername(cl, &peer);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_INT(peer.family, SC_AF_INET);
    CHECK_EQ_U64(peer.port, bound.port);
    CHECK_EQ_MEM(peer.addr, bound.addr, 4);

    rc = sc_net_accept(lh, 0, 1, &srv, &peer);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        goto cleanup;
    CHECK_EQ_INT(peer.family, SC_AF_INET);
    CHECK_EQ_U64(peer.port, cl_local.port);
    CHECK_EQ_MEM(peer.addr, cl_local.addr, 4);

    rc = sc_net_sockname(srv, &sn);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(sn.port, bound.port);
    CHECK_EQ_MEM(sn.addr, bound.addr, 4);

    rc = sc_net_peername(srv, &peer2);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(peer2.port, cl_local.port);
    CHECK_EQ_MEM(peer2.addr, cl_local.addr, 4);

    CHECK_EQ_INT(sc_net_setopt(cl, SC_OPT_NODELAY, 1), SC_OK);
    CHECK_EQ_INT(sc_net_setopt(srv, SC_OPT_NODELAY, 0), SC_OK);
    CHECK_EQ_INT(sc_net_setopt(cl, 9999, 0), -SC_E_INVAL);

    CHECK_EQ_INT(send_all(cl, msg, sizeof msg - 1u), SC_OK);
    CHECK_EQ_INT(recv_all(srv, got, sizeof msg - 1u), SC_OK);
    CHECK_EQ_MEM(got, msg, sizeof msg - 1u);

    CHECK_EQ_INT(send_all(srv, reply, sizeof reply - 1u), SC_OK);
    CHECK_EQ_INT(recv_all(cl, rbuf, sizeof reply - 1u), SC_OK);
    CHECK_EQ_MEM(rbuf, reply, sizeof reply - 1u);

    gotn = 99u;
    rc = sc_net_recv(srv, &b, 1, 0, 1, &gotn);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK_EQ_U64(gotn, 0);

    CHECK_EQ_INT(sc_net_shutdown(cl, 1), SC_OK);
    CHECK_EQ_INT(sc_net_shutdown(cl, 7), -SC_E_INVAL);
    rc = sc_net_recv(srv, &b, 1, 1000, 1, &gotn);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(gotn, 0);

    rc = sc_net_accept(lh, 0, 1, &extra, &peer2);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK_EQ_INT(extra, (sc_handle_t)-1);

cleanup:
    if (srv != (sc_handle_t)-1)
        CHECK_EQ_INT(sc_net_close(srv), SC_OK);
    if (cl != (sc_handle_t)-1)
        CHECK_EQ_INT(sc_net_close(cl), SC_OK);
    if (lh != (sc_handle_t)-1)
        CHECK_EQ_INT(sc_net_close(lh), SC_OK);
    CHECK_EQ_INT(sc_net_close((sc_handle_t)-1), -SC_E_INVAL);
}

static void test_udp_loopback(void)
{
    static const char msg[] = "hello";
    static const char long_msg[] = "abcdefgh";
    static const char cmsg[] = "conn";
    static const char rmsg[] = "reply";
    sc_sockaddr any4 = loopback_v4(0);
    sc_sockaddr ba;
    sc_sockaddr bb;
    sc_sockaddr sn;
    sc_sockaddr from;
    sc_sockaddr bad;
    sc_handle_t a = (sc_handle_t)-1;
    sc_handle_t b = (sc_handle_t)-1;
    char buf[32];
    size_t sent = 0;
    size_t got = 0;
    int rc;

    rc = sc_net_udp_bind(&any4, &a, &ba);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        return;
    rc = sc_net_udp_bind(&any4, &b, &bb);
    CHECK_EQ_INT(rc, SC_OK);
    if (rc != SC_OK)
        goto cleanup;
    CHECK(is_loopback_v4(&ba));
    CHECK(is_loopback_v4(&bb));
    CHECK(ba.port != 0);
    CHECK(bb.port != 0);
    CHECK(ba.port != bb.port);

    rc = sc_net_sockname(a, &sn);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(sn.port, ba.port);
    CHECK_EQ_MEM(sn.addr, ba.addr, 4);

    /* send/recv without a prior connect are InvalidInput. */
    rc = sc_net_send(b, msg, 1u, 1000, 1, &sent);
    CHECK_EQ_INT(rc, -SC_E_INVAL);
    rc = sc_net_sendto(a, msg, sizeof msg - 1u, &bb, &sent);
    CHECK_EQ_INT(rc, SC_OK);
    got = 99u;
    rc = sc_net_recv(b, buf, sizeof buf, 1000, 1, &got);
    CHECK_EQ_INT(rc, -SC_E_INVAL);
    CHECK_EQ_U64(got, 0u);
    got = 0;
    rc = sc_net_recvfrom(b, buf, sizeof buf, 1000, 1, &got, &from);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(got, sizeof msg - 1u);
    CHECK_EQ_MEM(buf, msg, sizeof msg - 1u);
    CHECK(is_loopback_v4(&from));
    CHECK_EQ_U64(from.port, ba.port);

    rc = sc_net_sendto(a, msg, sizeof msg - 1u, &bb, &sent);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(sent, sizeof msg - 1u);

    got = 0;
    rc = sc_net_recvfrom(b, buf, sizeof buf, 1000, 1, &got, &from);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(got, sizeof msg - 1u);
    CHECK_EQ_MEM(buf, msg, sizeof msg - 1u);
    CHECK(is_loopback_v4(&from));
    CHECK_EQ_U64(from.port, ba.port);

    got = 99u;
    rc = sc_net_recvfrom(b, buf, sizeof buf, 0, 1, &got, &from);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK_EQ_U64(got, 0);

    rc = sc_net_sendto(a, long_msg, sizeof long_msg - 1u, &bb, &sent);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(sent, sizeof long_msg - 1u);
    got = 0;
    rc = sc_net_recvfrom(b, buf, 3, 1000, 1, &got, &from);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(got, 3);
    CHECK_EQ_MEM(buf, long_msg, 3);
    got = 99u;
    rc = sc_net_recvfrom(b, buf, sizeof buf, 0, 1, &got, &from);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK_EQ_U64(got, 0);

    rc = sc_net_connect_udp(a, &bb);
    CHECK_EQ_INT(rc, SC_OK);
    rc = sc_net_send(a, cmsg, sizeof cmsg - 1u, 1000, 1, &sent);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(sent, sizeof cmsg - 1u);
    got = 0;
    rc = sc_net_recvfrom(b, buf, sizeof buf, 1000, 1, &got, &from);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(got, sizeof cmsg - 1u);
    CHECK_EQ_MEM(buf, cmsg, sizeof cmsg - 1u);
    CHECK_EQ_U64(from.port, ba.port);

    rc = sc_net_connect_udp(b, &ba);
    CHECK_EQ_INT(rc, SC_OK);
    rc = sc_net_send(b, rmsg, sizeof rmsg - 1u, 1000, 1, &sent);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(sent, sizeof rmsg - 1u);
    got = 0;
    rc = sc_net_recv(a, buf, sizeof buf, 1000, 1, &got);
    CHECK_EQ_INT(rc, SC_OK);
    CHECK_EQ_U64(got, sizeof rmsg - 1u);
    CHECK_EQ_MEM(buf, rmsg, sizeof rmsg - 1u);

    got = 99u;
    rc = sc_net_recv(a, buf, sizeof buf, 0, 1, &got);
    CHECK_EQ_INT(rc, -SC_E_TIMEDOUT);
    CHECK_EQ_U64(got, 0);

    CHECK_EQ_INT(sc_net_setopt(a, SC_OPT_BROADCAST, 1), SC_OK);
    CHECK_EQ_INT(sc_net_setopt(a, 9999, 1), -SC_E_INVAL);

    rc = sc_net_recvfrom((sc_handle_t)-1, buf, sizeof buf, 0, 1, &got, &from);
    CHECK_EQ_INT(rc, -SC_E_INVAL);

    memset(&bad, 0, sizeof bad);
    bad.family = 99;
    rc = sc_net_connect_udp(a, &bad);
    CHECK_EQ_INT(rc, -SC_E_INVAL);
    memset(&sn, 0, sizeof sn);
    {
        sc_handle_t badh = (sc_handle_t)-1;

        rc = sc_net_udp_bind(&bad, &badh, &sn);
        CHECK_EQ_INT(rc, -SC_E_INVAL);
        CHECK_EQ_INT(badh, (sc_handle_t)-1);
    }

cleanup:
    if (b != (sc_handle_t)-1)
        CHECK_EQ_INT(sc_net_close(b), SC_OK);
    if (a != (sc_handle_t)-1)
        CHECK_EQ_INT(sc_net_close(a), SC_OK);
}

static void test_net_invalid(void)
{
    sc_sockaddr a = loopback_v4(0);
    sc_sockaddr bound;
    sc_handle_t h = (sc_handle_t)-1;
    char buf[4];
    size_t got = 0;
    size_t sent = 0;
    uint8_t host[] = "localhost";

    CHECK_EQ_INT(sc_net_listen(NULL, 1, &h, &bound), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_listen(&a, 1, NULL, &bound), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_accept((sc_handle_t)-1, 0, 1, &h, NULL),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_connect(NULL, 0, 1, &h), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_recv((sc_handle_t)-1, buf, sizeof buf, 0, 1, &got),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_send((sc_handle_t)-1, buf, sizeof buf, 0, 1, &sent),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_recvfrom((sc_handle_t)-1, buf, 1, 0, 1, &got, NULL),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_sendto((sc_handle_t)-1, buf, 1, &a, &sent),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_sockname((sc_handle_t)-1, &bound), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_peername((sc_handle_t)-1, &bound), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_shutdown((sc_handle_t)-1, 1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_close((sc_handle_t)-1), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_setopt((sc_handle_t)-1, SC_OPT_NODELAY, 1),
                 -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_udp_bind(NULL, &h, &bound), -SC_E_INVAL);
    CHECK_EQ_INT(sc_net_resolve(host, sizeof host - 1u, 0, NULL, 1, &got),
                 -SC_E_INVAL);
}

int main(void)
{
    test_net_resolve();
    test_tcp_loopback();
    test_udp_loopback();
    test_net_invalid();
    TEST_MAIN_END();
}
