#include "craft_testrun.h"

#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define SC_REC_PASS 0
#define SC_REC_FAIL 1
#define SC_REC_SKIP 2

typedef struct sc_test_rec {
    int kind;
    char msg[256];
} sc_test_rec;

static int g_rec_fd = -1;
static int g_in_process = 0;
static jmp_buf g_jmp;
static sc_test_rec g_inproc_rec;

static void write_rec(int kind, const char *msg) {
    sc_test_rec r;
    memset(&r, 0, sizeof r);
    r.kind = kind;
    if (msg) {
        size_t n = strlen(msg);
        if (n >= sizeof r.msg) n = sizeof r.msg - 1u;
        memcpy(r.msg, msg, n);
    }
    if (g_in_process) {
        g_inproc_rec = r;
        longjmp(g_jmp, 1);
    }
    if (g_rec_fd >= 0) {
        ssize_t unused = write(g_rec_fd, &r, sizeof r);
        (void)unused;
    }
    _exit(kind == SC_REC_SKIP ? 0 : 1);
}

void sc_test_fail(const char *msg) {
    write_rec(SC_REC_FAIL, msg ? msg : "failed");
}

void sc_test_skip(const char *msg) {
    write_rec(SC_REC_SKIP, msg ? msg : "skipped");
}

static int matches_filter(const char *name, const char *filter) {
    if (!filter || !filter[0])
        return 1;
    return name && strstr(name, filter) != NULL;
}

static int run_isolated(const sc_test_case *tc, uint64_t timeout_ms, sc_test_rec *out, int *out_sig) {
    int pfd[2];
    pid_t pid;

    *out_sig = 0;
    memset(out, 0, sizeof *out);
    if (pipe(pfd) != 0) {
        out->kind = SC_REC_FAIL;
        strcpy(out->msg, "pipe failed");
        return -1;
    }
    fflush(stdout);
    fflush(stderr);
    pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        out->kind = SC_REC_FAIL;
        strcpy(out->msg, "fork failed");
        return -1;
    }
    if (pid == 0) {
        close(pfd[0]);
        g_rec_fd = pfd[1];
        g_in_process = 0;
        if (timeout_ms > 0) {
            unsigned secs = (unsigned)((timeout_ms + 999u) / 1000u);
            alarm(secs ? secs : 1u);
        }
        tc->fn();
        {
            sc_test_rec ok;
            ssize_t unused;
            memset(&ok, 0, sizeof ok);
            ok.kind = SC_REC_PASS;
            unused = write(pfd[1], &ok, sizeof ok);
            (void)unused;
        }
        close(pfd[1]);
        _exit(0);
    }

    close(pfd[1]);
    {
        ssize_t n = read(pfd[0], out, sizeof *out);
        int status = 0;
        close(pfd[0]);
        (void)waitpid(pid, &status, 0);
        if (n == (ssize_t)sizeof *out)
            return 0;
        if (WIFSIGNALED(status)) {
            *out_sig = WTERMSIG(status);
            out->kind = SC_REC_FAIL;
            if (*out_sig == SIGALRM)
                strcpy(out->msg, "timeout");
            else
                snprintf(out->msg, sizeof out->msg, "crash (signal %d)", *out_sig);
            return 0;
        }
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            out->kind = SC_REC_PASS;
            return 0;
        }
        out->kind = SC_REC_FAIL;
        snprintf(out->msg, sizeof out->msg, "exited with status %d",
                 WIFEXITED(status) ? WEXITSTATUS(status) : -1);
        return 0;
    }
}

static void run_in_process(const sc_test_case *tc, sc_test_rec *out) {
    g_in_process = 1;
    memset(&g_inproc_rec, 0, sizeof g_inproc_rec);
    if (setjmp(g_jmp) == 0) {
        tc->fn();
        out->kind = SC_REC_PASS;
    } else {
        *out = g_inproc_rec;
    }
    g_in_process = 0;
}

int sc_test_run_all(const sc_test_case *cases, size_t n, const sc_test_opts *opts) {
    const char *filter = opts ? opts->filter : NULL;
    int list_only = opts ? opts->list_only : 0;
    int no_isolate = opts ? opts->no_isolate : 0;
    uint64_t timeout_ms = opts ? opts->timeout_ms : 0;
    size_t i, total = 0, idx = 0, failures = 0;

    for (i = 0; i < n; i++)
        if (matches_filter(cases[i].name, filter))
            total++;

    if (list_only) {
        for (i = 0; i < n; i++)
            if (matches_filter(cases[i].name, filter))
                printf("%s\n", cases[i].name);
        return 0;
    }

    printf("TAP version 13\n1..%lu\n", (unsigned long)total);
    for (i = 0; i < n; i++) {
        sc_test_rec rec;
        int sig = 0;

        if (!matches_filter(cases[i].name, filter))
            continue;
        idx++;
        memset(&rec, 0, sizeof rec);

        if (no_isolate) {
            run_in_process(&cases[i], &rec);
        } else {
            (void)run_isolated(&cases[i], timeout_ms, &rec, &sig);
        }

        if (rec.kind == SC_REC_PASS) {
            printf("ok %lu - %s\n", (unsigned long)idx, cases[i].name);
        } else if (rec.kind == SC_REC_SKIP) {
            printf("ok %lu - %s # SKIP %s\n", (unsigned long)idx, cases[i].name, rec.msg);
        } else {
            printf("not ok %lu - %s # %s\n", (unsigned long)idx, cases[i].name, rec.msg);
            failures++;
        }
    }
    return failures == 0 ? 0 : 1;
}
