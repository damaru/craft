#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__linux__)
#include <sys/syscall.h>
#endif

#include "safec_os.h"

#include "internal.h"

#if defined(__GLIBC__) && !defined(_GNU_SOURCE)
extern int execvpe(const char *file, char *const argv[], char *const envp[]);
#endif

#ifndef NSIG
#define NSIG 65
#endif

static int sc_proc_spawn_fix_fd(int *fdp)
{
    int fd = *fdp;

    if (fd <= 2) {
        int nfd = fcntl(fd, F_DUPFD_CLOEXEC, 3);

        if (nfd < 0)
            return -1;
        (void)close(fd);
        *fdp = nfd;
        return 0;
    }
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0)
        return -1;
    return 0;
}

static int sc_proc_spawn_pipe(int p[2])
{
    if (pipe(p) != 0)
        return -1;
    if (sc_proc_spawn_fix_fd(&p[0]) != 0 || sc_proc_spawn_fix_fd(&p[1]) != 0) {
        (void)close(p[0]);
        (void)close(p[1]);
        p[0] = -1;
        p[1] = -1;
        return -1;
    }
    return 0;
}

static int sc_proc_spawn_str(const uint8_t *p, size_t n, char **out)
{
    return sc_pathz(p, n, NULL, 0, out);
}

static void sc_proc_spawn_free(char **v, size_t n)
{
    size_t i;

    if (v == NULL)
        return;
    for (i = 0; i < n; i++)
        free(v[i]);
    free(v);
}


static void sc_proc_spawn_close_extra(int keep, long max_fd)
{
#if defined(__linux__) && defined(SYS_close_range)
    if (keep > 3) {
        if (syscall(SYS_close_range, 3u, (unsigned)(keep - 1), 0u) != 0)
            goto fallback;
    }
    if (syscall(SYS_close_range, (unsigned)(keep + 1), ~0u, 0u) == 0)
        return;
fallback:
#endif
    {
        long fd;

        for (fd = 3; fd < max_fd; fd++) {
            if (fd != keep)
                (void)close((int)fd);
        }
    }
}

static int sc_proc_spawn_invalid(void)
{
    errno = EINVAL;
    return -SC_E_INVAL;
}

int sc_proc_spawn(const sc_proc_spec *spec, sc_child_t *c,
                  sc_handle_t pipes[3], uint32_t *pid)
{
    char **argv = NULL;
    char **envp = NULL;
    size_t argc;
    size_t envc;
    size_t i;
    char *progz = NULL;
    char *dirz = NULL;
    int made_argv = 0;
    int made_env = 0;
    int pp[3][2] = {{-1, -1}, {-1, -1}, {-1, -1}};
    int child_end[3] = {-1, -1, -1};
    int parent_end[3] = {-1, -1, -1};
    int errp[2] = {-1, -1};
    int saved = errno;
    int status = SC_OK;
    pid_t child;
    int child_err = 0;
    long max_fd;
    struct sc_child_impl *im;

    sc_proc_reap();
    if (pipes != NULL) {
        pipes[0] = SC_OS_BAD_HANDLE;
        pipes[1] = SC_OS_BAD_HANDLE;
        pipes[2] = SC_OS_BAD_HANDLE;
    }
    if (pid != NULL)
        *pid = 0;
    if (spec == NULL || c == NULL)
        return sc_proc_spawn_invalid();
    if (spec->prog.p == NULL || spec->prog.n == 0)
        return sc_proc_spawn_invalid();
    if (spec->argc > SIZE_MAX - 2 || (spec->argc > 0 && spec->argv == NULL))
        return sc_proc_spawn_invalid();
    if (spec->envc == SIZE_MAX || (spec->envc > 0 && spec->env == NULL))
        return sc_proc_spawn_invalid();
    for (i = 0; i < 3; i++) {
        if (spec->stdio[i] != SC_STDIO_INHERIT &&
            spec->stdio[i] != SC_STDIO_NULL &&
            spec->stdio[i] != SC_STDIO_PIPED)
            return sc_proc_spawn_invalid();
    }

    {
        int r = sc_proc_spawn_str(spec->prog.p, spec->prog.n, &progz);

        if (r != SC_OK) {
            status = r;
            goto fail;
        }
    }
    if (spec->has_dir) {
        int r = sc_proc_spawn_str(spec->dir.p, spec->dir.n, &dirz);

        if (r != SC_OK) {
            status = r;
            goto fail;
        }
    }

    argc = spec->argc;
    argv = (char **)calloc(argc + 2, sizeof *argv);
    if (argv == NULL) {
        status = -SC_E_NOMEM;
        goto fail;
    }
    argv[0] = progz;
    made_argv = 1;
    for (i = 0; i < argc; i++) {
        int r;

        if (spec->argv[i].n > 0 && spec->argv[i].p == NULL) {
            status = -SC_E_INVAL;
            goto fail;
        }
        r = sc_proc_spawn_str(spec->argv[i].p, spec->argv[i].n,
                              &argv[i + 1]);
        if (r != SC_OK) {
            status = r;
            goto fail;
        }
        made_argv++;
    }
    argv[argc + 1] = NULL;

    envc = spec->envc;
    envp = (char **)calloc(envc + 1, sizeof *envp);
    if (envp == NULL) {
        status = -SC_E_NOMEM;
        goto fail;
    }
    for (i = 0; i < envc; i++) {
        const sc_bytes *e = &spec->env[i];
        const uint8_t *eq;
        int r;

        if (e->n == 0 || e->p == NULL) {
            status = -SC_E_INVAL;
            goto fail;
        }
        eq = (const uint8_t *)memchr(e->p, '=', e->n);
        if (eq == NULL || eq == e->p) {
            status = -SC_E_INVAL;
            goto fail;
        }
        r = sc_proc_spawn_str(e->p, e->n, &envp[i]);
        if (r != SC_OK) {
            status = r;
            goto fail;
        }
        made_env++;
    }
    envp[envc] = NULL;

    for (i = 0; i < 3; i++) {
        if (spec->stdio[i] != SC_STDIO_PIPED)
            continue;
        if (sc_proc_spawn_pipe(pp[i]) != 0) {
            status = sc_errmap(errno);
            goto fail;
        }
        if (i == 0) {
            child_end[i] = pp[i][0];
            parent_end[i] = pp[i][1];
        } else {
            child_end[i] = pp[i][1];
            parent_end[i] = pp[i][0];
        }
        {
            int fl = fcntl(parent_end[i], F_GETFL, 0);

            if (fl < 0 || fcntl(parent_end[i], F_SETFL, fl | O_NONBLOCK) < 0) {
                status = sc_errmap(errno);
                goto fail;
            }
        }
    }
    if (sc_proc_spawn_pipe(errp) != 0) {
        status = sc_errmap(errno);
        goto fail;
    }

    max_fd = sysconf(_SC_OPEN_MAX);
    if (max_fd < 0 || max_fd > 65536)
        max_fd = 65536;
    child = fork();
    if (child < 0) {
        status = sc_errmap(errno);
        goto fail;
    }
    if (child == 0) {
        struct sigaction dfl;
        sigset_t empty;
        int err = 0;
        int j;

        memset(&dfl, 0, sizeof dfl);
        dfl.sa_handler = SIG_DFL;
        sigemptyset(&dfl.sa_mask);
        for (j = 1; j < NSIG; j++)
            (void)sigaction(j, &dfl, NULL);
        sigemptyset(&empty);
        (void)sigprocmask(SIG_SETMASK, &empty, NULL);

        for (j = 0; j < 3; j++) {
            int fd = -1;

            if (spec->stdio[j] == SC_STDIO_INHERIT)
                continue;
            if (spec->stdio[j] == SC_STDIO_NULL) {
                fd = open("/dev/null", j == 0 ? O_RDONLY : O_WRONLY);
                if (fd < 0) {
                    err = errno;
                    goto child_err;
                }
                if (fd != j) {
                    if (dup2(fd, j) < 0) {
                        err = errno;
                        (void)close(fd);
                        goto child_err;
                    }
                    (void)close(fd);
                }
            } else {
                fd = child_end[j];
                if (fd != j) {
                    if (dup2(fd, j) < 0) {
                        err = errno;
                        goto child_err;
                    }
                } else if (fcntl(fd, F_SETFD, 0) < 0) {
                    err = errno;
                    goto child_err;
                }
            }
        }
        sc_proc_spawn_close_extra(errp[1], max_fd);
        if (spec->has_dir && chdir(dirz) != 0) {
            err = errno;
            goto child_err;
        }
        execvpe(progz, argv, envp);
        err = errno;
child_err:
        {
            ssize_t wr = write(errp[1], &err, sizeof err);

            (void)wr;
        }
        _exit(127);
    }

    (void)close(errp[1]);
    errp[1] = -1;
    for (i = 0; i < 3; i++) {
        if (child_end[i] >= 0) {
            int fd = child_end[i];
            int k;

            for (k = 0; k < 2; k++) {
                if (pp[i][k] == fd)
                    pp[i][k] = -1;
            }
            (void)close(fd);
            child_end[i] = -1;
        }
    }

    {
        int got = 0;
        int read_err = 0;

        while (got < (int)sizeof child_err) {
            ssize_t r = read(errp[0], (char *)&child_err + got,
                             (size_t)((int)sizeof child_err - got));

            if (r < 0) {
                if (errno == EINTR)
                    continue;
                read_err = errno;
                break;
            }
            if (r == 0)
                break;
            got += (int)r;
        }
        (void)close(errp[0]);
        errp[0] = -1;
        if (got == (int)sizeof child_err) {
            int st;

            if (child_err == 0)
                child_err = EIO;
            while (waitpid(child, &st, 0) < 0 && errno == EINTR)
                ;
            status = sc_errmap(child_err);
            errno = child_err;
            goto fail;
        }
        if (read_err != 0) {
            int st;

            while (waitpid(child, &st, 0) < 0 && errno == EINTR)
                ;
            status = sc_errmap(read_err);
            errno = read_err;
            goto fail;
        }
    }

    im = SC_CHILD_IMPL(c);
    memset(c, 0, sizeof *c);
    im->pid = (long)child;
    im->pidfd = -1;
#if defined(__linux__) && defined(SYS_pidfd_open)
    {
        int pfd = (int)syscall(SYS_pidfd_open, child, 0);

        if (pfd >= 0) {
            int fixed = pfd;

            if (sc_proc_spawn_fix_fd(&fixed) != 0) {
                (void)close(pfd);
                pfd = -1;
            } else {
                pfd = fixed;
            }
        }
        if (pfd > 0)
            im->pidfd = pfd;
    }
#endif
    for (i = 0; i < 3; i++) {
        if (parent_end[i] >= 0) {
            if (pipes != NULL)
                pipes[i] = SC_OS_HANDLE(parent_end[i]);
            else
                (void)close(parent_end[i]);
            parent_end[i] = -1;
        }
    }
    if (pid != NULL)
        *pid = (uint32_t)child;
    sc_proc_spawn_free(argv, made_argv);
    if (envp != NULL)
        sc_proc_spawn_free(envp, made_env);
    free(dirz);
    errno = saved;
    return SC_OK;

fail:
    {
        int saved = errno;

        for (i = 0; i < 3; i++) {
            if (pp[i][0] >= 0)
                (void)close(pp[i][0]);
            if (pp[i][1] >= 0)
                (void)close(pp[i][1]);
        }
        if (errp[0] >= 0)
            (void)close(errp[0]);
        if (errp[1] >= 0)
            (void)close(errp[1]);
        sc_proc_spawn_free(argv, made_argv);
        if (argv == NULL && progz != NULL)
            free(progz);
        if (envp != NULL)
            sc_proc_spawn_free(envp, made_env);
        free(dirz);
        if (status == -SC_E_NOMEM)
            saved = ENOMEM;
        else if (status == -SC_E_INVAL)
            saved = EINVAL;
        errno = saved;
    }
    if (pipes != NULL) {
        pipes[0] = SC_OS_BAD_HANDLE;
        pipes[1] = SC_OS_BAD_HANDLE;
        pipes[2] = SC_OS_BAD_HANDLE;
    }
    return status;
}
