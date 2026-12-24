#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#include "craft_testrun.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define T_DEFAULT_SEED UINT64_C(0x5AFEC0DE5AFEC0DE)
#define T_BUF_CAP 2048u
#define T_MAX_LINES 64u
#define T_LINE_CAP T_BUF_CAP
#define T_SKIP_CAP 512u

typedef struct TRec {
    char buf[T_BUF_CAP];
    size_t len;
    uint16_t off[T_MAX_LINES];
    uint16_t lens[T_MAX_LINES];
    int n;
    int more;
    int skipped;
    char skip[T_SKIP_CAP];
    size_t skiplen;
} TRec;

typedef struct TWire {
    uint8_t kind; /* 1 failure line, 2 skip reason, 3 more-failures rollup */
    uint16_t len;
    char text[T_LINE_CAP];
} TWire;

static TRec g_rec;
static int g_active;
static int g_child_fd = -1;
static int g_child_lines;
static size_t g_child_bytes;
static int g_child_more;
static uint64_t g_seed = T_DEFAULT_SEED;

static void rec_reset(TRec *r) {
    memset(r, 0, sizeof *r);
}

static int rec_add(TRec *r, const char *line, size_t n) {
    size_t off;
    if (!r || r->n >= (int)T_MAX_LINES) {
        if (r) r->more++;
        return 0;
    }
    if (n > T_BUF_CAP) n = T_BUF_CAP;
    if (r->len + n > T_BUF_CAP) {
        size_t avail = T_BUF_CAP - r->len;
        if (avail < 4u) {
            r->more++;
            return 0;
        }
        /* Keep the failure but mark it truncated in place. */
        if (n > avail - 3u) n = avail - 3u;
        off = r->len;
        memcpy(r->buf + off, line, n);
        r->buf[off + n] = '.';
        r->buf[off + n + 1u] = '.';
        r->buf[off + n + 2u] = '.';
        n += 3u;
        r->len += n;
        r->off[r->n] = (uint16_t)off;
        r->lens[r->n] = (uint16_t)n;
        r->n++;
        return 1;
    }
    off = r->len;
    memcpy(r->buf + off, line, n);
    r->len += n;
    r->off[r->n] = (uint16_t)off;
    r->lens[r->n] = (uint16_t)n;
    r->n++;
    return 1;
}

static void rec_set_skip(TRec *r, const char *reason, size_t n) {
    if (!r) return;
    r->skipped = 1;
    if (!reason) n = 0;
    if (n >= T_SKIP_CAP) n = T_SKIP_CAP - 1u;
    if (n) memcpy(r->skip, reason, n);
    r->skip[n] = '\0';
    r->skiplen = n;
}

static size_t append_bytes(char *dst, size_t cap, size_t off,
                           const char *src, size_t n) {
    size_t room;
    if (!src || !n || off >= cap) return off;
    room = cap - off;
    if (n > room) n = room;
    memcpy(dst + off, src, n);
    return off + n;
}

static size_t append_cstr(char *dst, size_t cap, size_t off, const char *s) {
    return append_bytes(dst, cap, off, s, s ? strlen(s) : 0);
}

static size_t append_u32(char *dst, size_t cap, size_t off, uint32_t v) {
    char tmp[16];
    size_t n = 0;
    if (v == 0) {
        tmp[n++] = '0';
    } else {
        while (v > 0) {
            tmp[n++] = (char)('0' + (v % 10u));
            v /= 10u;
        }
    }
    while (n > 0) {
        n--;
        if (off < cap) dst[off++] = tmp[n];
    }
    return off;
}

static void format_failure_line(char *out, size_t cap, size_t *out_len,
                                const char *file, size_t file_len,
                                uint32_t line, const char *msg, size_t msg_len) {
    size_t n = 0;
    int truncated = 0;
    size_t full;

    /* Reserve 3 bytes for a trailing "..." when the line does not fit. */
    full = file_len + 1u + 10u + 2u + msg_len;
    if (full > cap) {
        truncated = 1;
        if (cap > 3u) cap -= 3u;
        else cap = 0;
    }
    n = append_bytes(out, cap, n, file, file_len);
    n = append_bytes(out, cap, n, ":", 1u);
    n = append_u32(out, cap, n, line);
    n = append_bytes(out, cap, n, ": ", 2u);
    n = append_bytes(out, cap, n, msg, msg_len);
    if (truncated) {
        n = append_cstr(out, n + 3u, n, "...");
    }
    *out_len = n;
}

static int wire_write(int fd, uint8_t kind, const char *text, size_t len) {
    TWire w;
    size_t off = 0;
    if (len > T_LINE_CAP) len = T_LINE_CAP;
    memset(&w, 0, sizeof w);
    w.kind = kind;
    w.len = (uint16_t)len;
    if (text && len) memcpy(w.text, text, len);
    while (off < sizeof w) {
        ssize_t k = write(fd, (const char *)&w + off, sizeof w - off);
        if (k < 0) {
            if (errno == EINTR) continue;
            return 0;
        }
        if (k == 0) return 0;
        off += (size_t)k;
    }
    return 1;
}

static void child_add(const char *line, size_t len) {
    if (g_child_lines >= (int)T_MAX_LINES ||
        g_child_bytes + len > T_BUF_CAP) {
        g_child_more++;
        return;
    }
    if (!wire_write(g_child_fd, 1, line, len)) {
        g_child_more++;
        return;
    }
    g_child_lines++;
    g_child_bytes += len;
}

static void child_flush_more(void) {
    char msg[64];
    int n;
    if (g_child_more <= 0 || g_child_fd < 0) return;
    n = snprintf(msg, sizeof msg, "... and %d more", g_child_more);
    if (n > 0) (void)wire_write(g_child_fd, 3, msg, (size_t)n);
    g_child_more = 0;
}

void sc_test_record(const char *file, size_t file_len, uint32_t line,
                    const char *msg, size_t msg_len) {
    char buf[T_LINE_CAP];
    size_t n = 0;

    if (!g_active) return;
    if (!file) { file = ""; file_len = 0; }
    if (!msg) { msg = ""; msg_len = 0; }
    if (file_len > 128u) file_len = 128u;
    if (msg_len > 1600u) msg_len = 1600u;
    format_failure_line(buf, sizeof buf, &n, file, file_len, line, msg, msg_len);
    if (g_child_fd >= 0) child_add(buf, n);
    else (void)rec_add(&g_rec, buf, n);
}

void sc_test_skip_record(const char *reason, size_t reason_len) {
    if (!g_active) return;
    if (!reason) reason_len = 0;
    if (reason_len > T_SKIP_CAP - 1u) reason_len = T_SKIP_CAP - 1u;
    if (g_child_fd >= 0) {
        (void)wire_write(g_child_fd, 2, reason, reason_len);
    } else {
        rec_set_skip(&g_rec, reason, reason_len);
    }
}

int sc_test_is_active(void) { return g_active; }

void sc_test_fail(const char *msg) {
    const char *m = msg ? msg : "failed";
    sc_test_record("", 0u, 0u, m, strlen(m));
}

void sc_test_skip(const char *msg) {
    const char *m = msg ? msg : "skipped";
    sc_test_skip_record(m, strlen(m));
}

uint64_t sc_test_seed_get(void) { return g_seed; }
void sc_test_seed_set(uint64_t seed) { g_seed = seed; }

static int matches_filter(const char *name, const char *filter) {
    if (!filter || !filter[0]) return 1;
    return name && strstr(name, filter) != NULL;
}

static int read_wire(int fd, TWire *w) {
    unsigned char *p = (unsigned char *)w;
    size_t got = 0;
    while (got < sizeof *w) {
        ssize_t n = read(fd, p + got, sizeof *w - got);
        if (n > 0) { got += (size_t)n; continue; }
        if (n == 0) return got == sizeof *w;
        if (errno == EINTR) continue;
        return 0;
    }
    return 1;
}

enum TOutcome { T_PASS, T_FAIL, T_SKIP, T_CRASH };

static void setup_timeout(uint64_t timeout_ms) {
    struct itimerval it;
    if (timeout_ms == 0) return;
    memset(&it, 0, sizeof it);
    it.it_value.tv_sec = (time_t)(timeout_ms / 1000u);
    it.it_value.tv_usec = (suseconds_t)((timeout_ms % 1000u) * 1000u);
    if (it.it_value.tv_sec == 0 && it.it_value.tv_usec == 0)
        it.it_value.tv_usec = 1000;
    (void)setitimer(ITIMER_REAL, &it, NULL);
}

static enum TOutcome run_isolated(const sc_test_case *tc, uint64_t timeout_ms,
                                  TRec *out, char *crash, size_t crash_cap) {
    int pfd[2];
    pid_t pid;
    int status = 0;

    rec_reset(out);
    crash[0] = '\0';
    if (pipe(pfd) != 0) {
        snprintf(crash, crash_cap, "pipe failed");
        return T_CRASH;
    }
    fflush(stdout);
    fflush(stderr);
    pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        snprintf(crash, crash_cap, "fork failed");
        return T_CRASH;
    }
    if (pid == 0) {
        close(pfd[0]);
        g_child_fd = pfd[1];
        g_child_lines = 0;
        g_child_bytes = 0;
        g_child_more = 0;
        g_active = 1;
        setup_timeout(timeout_ms);
        tc->fn();
        child_flush_more();
        close(pfd[1]);
        g_child_fd = -1;
        g_active = 0;
        _exit(0);
    }

    close(pfd[1]);
    for (;;) {
        TWire w;
        if (!read_wire(pfd[0], &w)) break;
        if (w.kind == 1) {
            (void)rec_add(out, w.text, w.len);
        } else if (w.kind == 2) {
            rec_set_skip(out, w.text, w.len);
        } else if (w.kind == 3) {
            char rb[96];
            size_t n = w.len;
            if (n > sizeof w.text) n = sizeof w.text;
            memcpy(rb, w.text, n);
            rb[n < sizeof rb ? n : sizeof rb - 1u] = '\0';
            (void)rec_add(out, rb, strlen(rb));
        }
    }
    close(pfd[0]);
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            snprintf(crash, crash_cap, "wait failed");
            return T_CRASH;
        }
    }
    if (out->n > 0) return T_FAIL;
    if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        if (sig == SIGALRM) snprintf(crash, crash_cap, "timeout");
        else snprintf(crash, crash_cap, "crash (signal %d)", sig);
        return T_CRASH;
    }
    if (WIFEXITED(status)) {
        int st = WEXITSTATUS(status);
        if (st != 0) {
            char line[96];
            snprintf(line, sizeof line, "exited with status %d", st);
            (void)rec_add(out, line, strlen(line));
            return T_FAIL;
        }
    }
    if (out->skipped) return T_SKIP;
    return T_PASS;
}

static void print_failures(const TRec *r) {
    int i;
    for (i = 0; i < r->n; i++) {
        size_t off = r->off[i], len = r->lens[i];
        if (off + len <= T_BUF_CAP && len > 0u) {
            printf("# ");
            (void)fwrite(r->buf + off, 1u, len, stdout);
            putchar('\n');
        }
    }
    if (r->more > 0)
        printf("# ... and %d more\n", r->more);
}

int sc_test_run_all(const sc_test_case *cases, size_t n, const sc_test_opts *opts) {
    const char *filter = opts ? opts->filter : NULL;
    int list_only = opts ? opts->list_only : 0;
    int no_isolate = opts ? opts->no_isolate : 0;
    uint64_t timeout_ms = opts ? opts->timeout_ms : 0;
    size_t i, total = 0, idx = 0;
    int passed = 0, failed = 0, crashed = 0, skipped = 0, notrun = 0;
    int have_filter = filter && filter[0];

    if (opts) g_seed = opts->seed;
    for (i = 0; i < n; i++)
        if (matches_filter(cases[i].name, filter))
            total++;

    if (list_only) {
        for (i = 0; i < n; i++)
            if (matches_filter(cases[i].name, filter))
                printf("%s\n", cases[i].name);
        if (have_filter && total == 0) return 2;
        return 0;
    }

    printf("TAP version 13\n1..%lu\n", (unsigned long)total);
    if (have_filter && total == 0) {
        printf("# passed 0, failed 0, crashed 0, skipped 0, not run 0\n");
        fflush(stdout);
        return 2;
    }
    for (i = 0; i < n; i++) {
        const sc_test_case *tc = &cases[i];
        TRec rec;
        char crash[64];
        enum TOutcome oc;

        if (!matches_filter(tc->name, filter)) continue;
        idx++;
        rec_reset(&rec);
        crash[0] = '\0';
        if (no_isolate) {
            printf("# running: %s\n", tc->name ? tc->name : "");
            fflush(stdout);
            rec_reset(&g_rec);
            g_child_fd = -1;
            g_active = 1;
            tc->fn();
            g_active = 0;
            rec = g_rec;
            if (rec.n > 0) oc = T_FAIL;
            else if (rec.skipped) oc = T_SKIP;
            else oc = T_PASS;
        } else {
            oc = run_isolated(tc, timeout_ms, &rec, crash, sizeof crash);
        }

        switch (oc) {
        case T_PASS:
            printf("ok %lu - %s\n", (unsigned long)idx, tc->name ? tc->name : "");
            passed++;
            break;
        case T_SKIP:
            printf("ok %lu - %s # SKIP", (unsigned long)idx, tc->name ? tc->name : "");
            if (rec.skiplen > 0u)
                printf(" %.*s", (int)rec.skiplen, rec.skip);
            putchar('\n');
            skipped++;
            break;
        case T_CRASH:
            printf("not ok %lu - %s\n", (unsigned long)idx, tc->name ? tc->name : "");
            print_failures(&rec);
            if (crash[0]) printf("# %s\n", crash);
            crashed++;
            break;
        case T_FAIL:
        default:
            printf("not ok %lu - %s\n", (unsigned long)idx, tc->name ? tc->name : "");
            print_failures(&rec);
            failed++;
            break;
        }
    }
    printf("# passed %d, failed %d, crashed %d, skipped %d, not run %d\n",
           passed, failed, crashed, skipped, notrun);
    fflush(stdout);
    return (failed + crashed + notrun) == 0 ? 0 : 1;
}
