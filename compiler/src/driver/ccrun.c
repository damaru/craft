#define _POSIX_C_SOURCE 200809L

#include "driver/ccdrv.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    char *p;
    size_t n, cap;
} Buf;

static void buf_add(Buf *b, const char *s, size_t n) {
    size_t need = b->n + n + 1;
    size_t cap = b->cap ? b->cap : 256;

    while (cap < need)
        cap *= 2;
    if (cap != b->cap) {
        b->p = xrealloc(b->p, cap);
        b->cap = cap;
    }
    if (n)
        memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}

static void buf_done(Buf *b) {
    if (!b->p) {
        b->p = xmalloc(1);
        b->p[0] = 0;
    }
}

static void fd_close(int *fd) {
    if (*fd >= 0) {
        close(*fd);
        *fd = -1;
    }
}

static int spawn(char *const argv[], int *op, int *er, int *ep) {
    pid_t pid = fork();

    if (pid != 0)
        return (int)pid;

    close(op[0]);
    close(er[0]);
    close(ep[0]);
    if (dup2(op[1], STDOUT_FILENO) < 0 || dup2(er[1], STDERR_FILENO) < 0)
        _exit(127);
    if (op[1] != STDOUT_FILENO && op[1] != STDERR_FILENO)
        close(op[1]);
    if (er[1] != STDOUT_FILENO && er[1] != STDERR_FILENO)
        close(er[1]);
    execvp(argv[0], argv);

    {
        int e = errno;

        (void)!write(ep[1], &e, sizeof e);
    }
    _exit(127);
}

static void drain(Buf *out, Buf *err, int *ofd, int *efd) {
    struct pollfd pfd[2];
    int open_n = 2;

    pfd[0].fd = *ofd;
    pfd[0].events = POLLIN;
    pfd[1].fd = *efd;
    pfd[1].events = POLLIN;

    while (open_n > 0) {
        int rc = poll(pfd, 2, -1);

        if (rc < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        for (int i = 0; i < 2; i++) {
            char chunk[4096];
            ssize_t n;

            if (pfd[i].fd < 0 || pfd[i].revents == 0)
                continue;
            n = read(pfd[i].fd, chunk, sizeof chunk);
            if (n > 0) {
                buf_add(i == 0 ? out : err, chunk, (size_t)n);
                continue;
            }
            if (n < 0 && errno == EINTR)
                continue;
            fd_close(&pfd[i].fd);
            open_n--;
        }
    }
    if (pfd[0].fd >= 0)
        fd_close(&pfd[0].fd);
    if (pfd[1].fd >= 0)
        fd_close(&pfd[1].fd);
}

int cc_run(char *const argv[], CcRun *r) {
    int op[2] = { -1, -1 }, er[2] = { -1, -1 }, ep[2] = { -1, -1 };
    Buf out = { 0 }, err = { 0 };
    int status = -1, exec_errno = 0;
    pid_t pid;

    if (!argv || !argv[0])
        goto done;
    if (pipe(op) != 0 || pipe(er) != 0 || pipe(ep) != 0)
        goto done;
    if (fcntl(ep[1], F_SETFD, FD_CLOEXEC) < 0)
        goto done;

    pid = (pid_t)spawn(argv, op, er, ep);
    if (pid < 0)
        goto done;
    fd_close(&op[1]);
    fd_close(&er[1]);
    fd_close(&ep[1]);

    {
        int ofd = op[0], efd = er[0];

        drain(&out, &err, &ofd, &efd);
        op[0] = ofd;
        er[0] = efd;
    }

    {
        int st;

        while (waitpid(pid, &st, 0) < 0)
            if (errno != EINTR)
                goto done;
        if (WIFEXITED(st))
            status = WEXITSTATUS(st);
        else if (WIFSIGNALED(st))
            status = 128 + WTERMSIG(st);
        else
            status = -1;
    }

    {
        int e;
        ssize_t n;

        do
            n = read(ep[0], &e, sizeof e);
        while (n < 0 && errno == EINTR);
        if (n == (ssize_t)sizeof e)
            exec_errno = e;
    }
    if (exec_errno)
        status = -1;

done:
    fd_close(&op[0]);
    fd_close(&op[1]);
    fd_close(&er[0]);
    fd_close(&er[1]);
    fd_close(&ep[0]);
    fd_close(&ep[1]);
    buf_done(&out);
    buf_done(&err);
    r->status = status;
    r->out = out.p;
    r->err = err.p;
    r->nerr = err.n;
    return status;
}
