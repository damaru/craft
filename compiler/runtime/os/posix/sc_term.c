/* POSIX terminal binding for std/readline (spec/lib/readline.md, spec/bindings.md). */

#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "craft_os.h"

static int term_status(int e)
{
    if (e == ENOTTY || e == EINVAL)
        return -SC_E_UNSUPPORTED;
    if (e == EINTR)
        return -SC_E_INTR;
    if (e == EPIPE)
        return -SC_E_PIPE;
    return -SC_E_OTHER;
}

int sc_term_isatty(int fd, int *out)
{
    if (!out)
        return -SC_E_INVAL;
    *out = isatty(fd) ? 1 : 0;
    return SC_OK;
}

int sc_term_enter_raw(int fd, void *saved, size_t *saved_len)
{
    struct termios t;
    struct termios raw;

    if (!saved || !saved_len || *saved_len < sizeof(t) || fd < 0)
        return -SC_E_INVAL;
    if (tcgetattr(fd, &t) != 0)
        return term_status(errno);
    memcpy(saved, &t, sizeof(t));
    raw = t;
    raw.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_iflag &= ~(tcflag_t)(IXON | ICRNL | BRKINT | INPCK | ISTRIP);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(fd, TCSANOW, &raw) != 0)
        return term_status(errno);
    *saved_len = sizeof(t);
    return SC_OK;
}

int sc_term_leave_raw(int fd, const void *saved, size_t saved_len)
{
    if (!saved || saved_len < sizeof(struct termios) || fd < 0)
        return -SC_E_INVAL;
    if (tcsetattr(fd, TCSANOW, (const struct termios *)saved) != 0)
        return term_status(errno);
    return SC_OK;
}

int sc_term_size(int fd, uint32_t *cols, uint32_t *rows)
{
    struct winsize ws;

    if (!cols || !rows)
        return -SC_E_INVAL;
    if (ioctl(fd, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        *cols = ws.ws_col;
        *rows = ws.ws_row;
    } else {
        *cols = 80;
        *rows = 24;
    }
    return SC_OK;
}

int sc_term_read(int fd, uint8_t *buf, size_t cap, uint64_t timeout_ms, size_t *got)
{
    struct pollfd pfd;
    int timeout;
    int pr;
    ssize_t n;

    if (!got || (!buf && cap))
        return -SC_E_INVAL;
    *got = 0;
    if (cap == 0 || fd < 0)
        return cap == 0 ? SC_OK : -SC_E_INVAL;
    timeout = timeout_ms > (uint64_t)INT_MAX ? INT_MAX : (int)timeout_ms;
    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    do {
        pr = poll(&pfd, 1, timeout);
    } while (pr < 0 && errno == EINTR);
    if (pr < 0)
        return term_status(errno);
    if (pr == 0)
        return SC_OK;
    if (pfd.revents & (POLLIN | POLLPRI)) {
        do {
            n = read(fd, buf, cap);
        } while (n < 0 && errno == EINTR);
        if (n > 0) {
            *got = (size_t)n;
            return SC_OK;
        }
        if (n == 0)
            return -SC_E_PIPE;
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return SC_OK;
        return term_status(errno);
    }
    if (pfd.revents & (POLLHUP | POLLERR | POLLNVAL))
        return -SC_E_PIPE;
    return SC_OK;
}

int sc_term_write(int fd, const uint8_t *buf, size_t len, size_t *wrote)
{
    ssize_t n;

    if (!wrote || (!buf && len) || fd < 0)
        return -SC_E_INVAL;
    *wrote = 0;
    if (len == 0)
        return SC_OK;
    do {
        n = write(fd, buf, len);
    } while (n < 0 && errno == EINTR);
    if (n < 0)
        return term_status(errno);
    *wrote = (size_t)n;
    return SC_OK;
}

int sc_term_clear(int fd)
{
    static const uint8_t seq[] = "\x1b[2J\x1b[H";
    size_t wrote = 0;
    int rc = sc_term_write(fd, seq, sizeof(seq) - 1, &wrote);

    return rc == SC_OK && wrote == sizeof(seq) - 1 ? SC_OK : (rc == SC_OK ? -SC_E_OTHER : rc);
}
